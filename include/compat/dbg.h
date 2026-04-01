/*
 * dbg.h — Debug trace and error logging macros.
 * Prints to stderr when the corresponding flag is defined, compiles to
 * nothing otherwise. Lightweight standalone header — no engine dependencies.
 *
 * Flags (set via -D at compile time):
 *   DEBUG           — generic engine traces         → DBG()
 *   DEBUG_AUDIO     — audio subsystem               → DBG_AUD()
 *   DEBUG_GRAPHICS  — rendering / graphics           → DBG_GFX()
 *   DEBUG_AI        — AI / pathfinding               → DBG_AI()
 *
 * Error macros (always active, write to error.log on Android):
 *   ERR()           — generic errors
 *   ERR_AUD()       — audio errors
 *   ERR_GFX()       — graphics errors
 *   ERR_AI()        — AI errors
 */

#ifndef DBG_H
#define DBG_H

#include <cstdio>

#ifdef __ANDROID__
#include <android/log.h>
#endif

/* ---- Verbose debug macros (compile-time gated) ---- */

#define DBG_PRINT(tag, fmt, ...) \
    do { fprintf(stderr, "[" tag "] " fmt "\n", ##__VA_ARGS__); fflush(stderr); } while(0)

/* Generic */
#if defined(DEBUG)
#define DBG(fmt, ...) DBG_PRINT("DBG", fmt, ##__VA_ARGS__)
#else
#define DBG(fmt, ...) ((void)0)
#endif

/* Audio */
#if defined(DEBUG_AUDIO)
#define DBG_AUD(fmt, ...) DBG_PRINT("AUD", fmt, ##__VA_ARGS__)
#else
#define DBG_AUD(fmt, ...) ((void)0)
#endif

/* Graphics */
#if defined(DEBUG_GRAPHICS) || defined(DEBUG)
#define DBG_GFX(fmt, ...) DBG_PRINT("GFX", fmt, ##__VA_ARGS__)
#else
#define DBG_GFX(fmt, ...) ((void)0)
#endif

/* AI */
#if defined(DEBUG_AI)
#define DBG_AI(fmt, ...) DBG_PRINT("AI", fmt, ##__VA_ARGS__)
#else
#define DBG_AI(fmt, ...) ((void)0)
#endif

/* ---- Error macros (always active) ---- */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Error log file handle — opened once at startup via Err_Log_Init().
 * On Android, errors are appended to <files_dir>/error.log.
 * On desktop, errors go to stderr only.
 */
extern FILE* g_err_log_file;

void Err_Log_Init(const char* log_dir);
void Err_Crash_Handler_Init(void);
void Err_Log_Shutdown(void);

#ifdef __cplusplus
}
#endif

#ifdef __ANDROID__

#define ERR_LOG_TAG "blueops_rts"

#define ERR_PRINT(tag, fmt, ...) \
    do { \
        __android_log_print(ANDROID_LOG_ERROR, ERR_LOG_TAG, "[" tag "] " fmt, ##__VA_ARGS__); \
        if (g_err_log_file) { \
            fprintf(g_err_log_file, "[" tag "] " fmt "\n", ##__VA_ARGS__); \
            fflush(g_err_log_file); \
        } \
    } while(0)

#else

#define ERR_PRINT(tag, fmt, ...) \
    do { fprintf(stderr, "[" tag "] " fmt "\n", ##__VA_ARGS__); fflush(stderr); } while(0)

#endif

#define ERR(fmt, ...)     ERR_PRINT("ERR",     fmt, ##__VA_ARGS__)
#define ERR_AUD(fmt, ...) ERR_PRINT("ERR:AUD", fmt, ##__VA_ARGS__)
#define ERR_GFX(fmt, ...) ERR_PRINT("ERR:GFX", fmt, ##__VA_ARGS__)
#define ERR_AI(fmt, ...)  ERR_PRINT("ERR:AI",  fmt, ##__VA_ARGS__)

#endif /* DBG_H */
