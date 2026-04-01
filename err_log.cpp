/*
 * err_log.cpp — Error log file backend + native crash handler.
 *
 * On Android, Err_Log_Init() opens <log_dir>/error.log for appending.
 * ERR_*() macros in dbg.h write to this file via g_err_log_file.
 * On desktop, errors go to stderr only (no file needed).
 *
 * Err_Crash_Handler_Init() installs signal handlers for SIGSEGV, SIGABRT,
 * SIGFPE, SIGBUS that write crash info to error.log before re-raising.
 */

#include "dbg.h"
#include <cstdint>
#include <cstring>
#include <ctime>
#include <csignal>
#ifndef _WIN32
#include <unistd.h>
#include <sys/types.h>
#endif

#ifdef __ANDROID__
#include <unwind.h>
#include <dlfcn.h>
#include <sys/syscall.h>
#if defined(__aarch64__)
#include <sys/ucontext.h>
#endif
#elif !defined(_WIN32)
#include <execinfo.h>
#endif

FILE* g_err_log_file = nullptr;
#ifndef _WIN32
static int g_err_log_fd = -1;
#endif

/* ---- Async-signal-safe write helpers ---- */

#ifndef _WIN32
static void safe_write(const char* s)
{
    if (g_err_log_fd >= 0)
        write(g_err_log_fd, s, strlen(s));
}

static void safe_write_hex(uintptr_t val)
{
    char buf[20];
    buf[19] = '\0';
    int i = 18;
    if (val == 0) {
        buf[i--] = '0';
    } else {
        while (val && i >= 2) {
            int d = val & 0xF;
            buf[i--] = (d < 10) ? ('0' + d) : ('a' + d - 10);
            val >>= 4;
        }
    }
    buf[i--] = 'x';
    buf[i] = '0';
    safe_write(&buf[i]);
}

static void safe_write_dec(long val)
{
    char buf[24];
    int i = 23;
    buf[i] = '\0';
    int neg = (val < 0);
    unsigned long v = neg ? (unsigned long)(-val) : (unsigned long)val;
    if (v == 0) {
        buf[--i] = '0';
    } else {
        while (v && i > 1) {
            buf[--i] = '0' + (v % 10);
            v /= 10;
        }
    }
    if (neg) buf[--i] = '-';
    safe_write(&buf[i]);
}
#endif /* _WIN32 */

/* ---- Backtrace (Android only) ---- */

#ifdef __ANDROID__
struct BacktraceState {
    uintptr_t* addrs;
    int max;
    int count;
};

static _Unwind_Reason_Code unwind_callback(struct _Unwind_Context* ctx, void* arg)
{
    BacktraceState* state = (BacktraceState*)arg;
    uintptr_t pc = _Unwind_GetIP(ctx);
    if (pc && state->count < state->max) {
        state->addrs[state->count++] = pc;
    }
    return _URC_NO_REASON;
}
#endif

#ifndef _WIN32

/* ---- Signal handler ---- */

static const char* signal_name(int sig)
{
    switch (sig) {
        case SIGSEGV: return "SIGSEGV (segmentation fault)";
        case SIGABRT: return "SIGABRT (abort)";
        case SIGFPE:  return "SIGFPE (floating point exception)";
        case SIGBUS:  return "SIGBUS (bus error)";
        default:      return "UNKNOWN";
    }
}

static const char* signal_code_name(int sig, int code)
{
    if (sig == SIGSEGV) {
        switch (code) {
            case SEGV_MAPERR: return "SEGV_MAPERR (address not mapped)";
            case SEGV_ACCERR: return "SEGV_ACCERR (invalid permissions)";
        }
    } else if (sig == SIGBUS) {
        switch (code) {
            case BUS_ADRALN: return "BUS_ADRALN (invalid alignment)";
            case BUS_ADRERR: return "BUS_ADRERR (nonexistent physical address)";
            case BUS_OBJERR: return "BUS_OBJERR (object-specific hardware error)";
        }
    } else if (sig == SIGFPE) {
        switch (code) {
            case FPE_INTDIV: return "FPE_INTDIV (integer divide by zero)";
            case FPE_INTOVF: return "FPE_INTOVF (integer overflow)";
            case FPE_FLTDIV: return "FPE_FLTDIV (float divide by zero)";
            case FPE_FLTOVF: return "FPE_FLTOVF (float overflow)";
            case FPE_FLTUND: return "FPE_FLTUND (float underflow)";
            case FPE_FLTINV: return "FPE_FLTINV (invalid float operation)";
        }
    }
    return nullptr;
}

static struct sigaction g_old_handlers[32];

static void crash_handler(int sig, siginfo_t* info, void* ucontext)
{
    /* On desktop, redirect crash output to stderr if no log file is open */
    if (g_err_log_fd < 0)
        g_err_log_fd = STDERR_FILENO;

    safe_write("\n========== NATIVE CRASH ==========\n");

    /* Signal info */
    safe_write("[CRASH] Signal: ");
    safe_write(signal_name(sig));
    safe_write("\n");

    /* Signal code (reason) */
    if (info) {
        const char* code_name = signal_code_name(sig, info->si_code);
        safe_write("[CRASH] Code:   ");
        if (code_name) {
            safe_write(code_name);
        } else {
            safe_write_dec(info->si_code);
        }
        safe_write("\n");
    }

    /* Fault address */
    safe_write("[CRASH] Fault addr: ");
    if (info && info->si_addr)
        safe_write_hex((uintptr_t)info->si_addr);
    else
        safe_write("(null)");
    safe_write("\n");

    /* PID / TID */
    safe_write("[CRASH] pid: ");
    safe_write_dec(getpid());
    safe_write("  tid: ");
#ifdef __ANDROID__
    safe_write_dec(syscall(SYS_gettid));
#else
    safe_write_dec(getpid());
#endif
    safe_write("\n");

#ifdef __ANDROID__
    /* Fault address library resolution via dladdr */
    if (info && info->si_addr) {
        Dl_info dl;
        if (dladdr(info->si_addr, &dl)) {
            safe_write("[CRASH] Fault in: ");
            safe_write(dl.dli_fname ? dl.dli_fname : "???");
            safe_write(" (base ");
            safe_write_hex((uintptr_t)dl.dli_fbase);
            safe_write(", offset ");
            safe_write_hex((uintptr_t)info->si_addr - (uintptr_t)dl.dli_fbase);
            safe_write(")");
            if (dl.dli_sname) {
                safe_write(" near ");
                safe_write(dl.dli_sname);
                safe_write("+");
                safe_write_hex((uintptr_t)info->si_addr - (uintptr_t)dl.dli_saddr);
            }
            safe_write("\n");
        }
    }

    /* CPU registers (arm64) */
#if defined(__aarch64__)
    if (ucontext) {
        ucontext_t* uc = (ucontext_t*)ucontext;
        mcontext_t* mc = &uc->uc_mcontext;
        safe_write("[CRASH] Registers:\n");

        const char* reg_names[] = {
            "  x0=", "  x1=", "  x2=", "  x3=",
            "  x4=", "  x5=", "  x6=", "  x7=",
            "  x8=", "  x9=", " x10=", " x11=",
            " x12=", " x13=", " x14=", " x15=",
            " x16=", " x17=", " x18=", " x19=",
            " x20=", " x21=", " x22=", " x23=",
            " x24=", " x25=", " x26=", " x27=",
            " x28=", " x29=", "  lr=",
        };
        for (int i = 0; i < 31; i++) {
            safe_write(reg_names[i]);
            safe_write_hex(mc->regs[i]);
            if ((i % 4) == 3 || i == 30)
                safe_write("\n");
        }
        safe_write("  sp=");
        safe_write_hex(mc->sp);
        safe_write("  pc=");
        safe_write_hex(mc->pc);
        safe_write("\n");

        /* Resolve PC to library */
        Dl_info pc_dl;
        if (dladdr((void*)mc->pc, &pc_dl)) {
            safe_write("[CRASH] PC in: ");
            safe_write(pc_dl.dli_fname ? pc_dl.dli_fname : "???");
            safe_write(" (offset ");
            safe_write_hex(mc->pc - (uintptr_t)pc_dl.dli_fbase);
            safe_write(")");
            if (pc_dl.dli_sname) {
                safe_write(" ");
                safe_write(pc_dl.dli_sname);
                safe_write("+");
                safe_write_hex(mc->pc - (uintptr_t)pc_dl.dli_saddr);
            }
            safe_write("\n");
        }
    }
#endif /* __aarch64__ */

    /* Backtrace with library resolution */
    uintptr_t addrs[64];
    BacktraceState state = { addrs, 64, 0 };
    _Unwind_Backtrace(unwind_callback, &state);

    if (state.count > 0) {
        safe_write("[CRASH] Backtrace:\n");
        for (int i = 0; i < state.count; i++) {
            safe_write("  #");
            if (i >= 10) {
                char d = '0' + (i / 10);
                write(g_err_log_fd, &d, 1);
            }
            char d = '0' + (i % 10);
            write(g_err_log_fd, &d, 1);
            safe_write(": ");
            safe_write_hex(addrs[i]);

            /* Resolve to library + symbol */
            Dl_info dl;
            if (dladdr((void*)addrs[i], &dl)) {
                safe_write("  ");
                safe_write(dl.dli_fname ? dl.dli_fname : "???");
                safe_write(" (offset ");
                safe_write_hex(addrs[i] - (uintptr_t)dl.dli_fbase);
                safe_write(")");
                if (dl.dli_sname) {
                    safe_write(" ");
                    safe_write(dl.dli_sname);
                    safe_write("+");
                    safe_write_hex(addrs[i] - (uintptr_t)dl.dli_saddr);
                }
            }
            safe_write("\n");
        }
    }
#else
    /* Desktop: use execinfo backtrace */
    {
        void* bt[64];
        int n = backtrace(bt, 64);
        if (n > 0) {
            safe_write("[CRASH] Backtrace:\n");
            backtrace_symbols_fd(bt, n, g_err_log_fd);
        }
    }
#endif /* __ANDROID__ */

    safe_write("===================================\n");

    /* Flush */
    if (g_err_log_fd >= 0)
        fsync(g_err_log_fd);

    /* Re-raise with default handler to get tombstone / core dump */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_DFL;
    sigaction(sig, &sa, nullptr);
    raise(sig);
}

/* ---- Public API ---- */

void Err_Log_Init(const char* log_dir)
{
    if (!log_dir || !*log_dir) return;
    if (g_err_log_file) return; /* already open */

    char path[1024];
    snprintf(path, sizeof(path), "%s/error.log", log_dir);

    g_err_log_file = fopen(path, "a");
    if (g_err_log_file) {
#ifndef _WIN32
        g_err_log_fd = fileno(g_err_log_file);
#endif
        /* Write session separator */
        time_t now = time(nullptr);
        struct tm* t = localtime(&now);
        char ts[64];
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", t);
        fprintf(g_err_log_file, "\n--- Session started: %s ---\n", ts);
        fflush(g_err_log_file);
    }
}

void Err_Crash_Handler_Init(void)
{
    const int signals[] = { SIGSEGV, SIGABRT, SIGFPE, SIGBUS };
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = crash_handler;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);

    for (int i = 0; i < 4; i++) {
        sigaction(signals[i], &sa, &g_old_handlers[signals[i]]);
    }
}

#else /* _WIN32 */
void Err_Crash_Handler_Init(void) { /* no-op: no POSIX signals on Windows */ }
#endif /* _WIN32 */

void Err_Log_Shutdown(void)
{
    if (g_err_log_file) {
        fclose(g_err_log_file);
        g_err_log_file = nullptr;
#ifndef _WIN32
        g_err_log_fd = -1;
#endif
    }
}
