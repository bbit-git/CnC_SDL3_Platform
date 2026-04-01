/*
 * sdl3_data.cpp — Game data source discovery and configuration (Red Alert).
 *
 * Handles ~/.cnc_ra.cfg loading, builtin Steam/CD-ROM paths,
 * Android storage scanning, --list, and --help.
 */

#include <SDL3/SDL.h>
#include "function.h"
#include "sdl3_data.h"

#ifdef __ANDROID__
#include <android/log.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#define ALOG(...) __android_log_print(ANDROID_LOG_INFO, "redops_rts", __VA_ARGS__)
#endif

/* ---- data source table ---- */

struct DataSource {
    const char* label;
    const char* type;
    const char* path;
};

/* In normal mode: Steam (remastered) paths come first, CD-ROM last.
** In --legacy mode: CD-ROM first so original 1.x data takes priority.
** Remastered paths have updated scenario files (NewINIFormat=3 with MapPack).
** CD-ROM paths have original 1996 files (NewINIFormat=0, no MapPack). */
static const DataSource builtin_sources_remastered[] = {
    {"Steam CD1 (direct)",        "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/CD1/"},
    {"Steam Aftermath (direct)",  "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/AFTERMATH/"},
    {"Steam Counterstrike (dir)", "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/COUNTERSTRIKE/"},
    {"Steam CD1 (local)",         "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/CD1/"},
    {"Steam Aftermath (local)",   "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/AFTERMATH/"},
    {"Steam Counterstrike (loc)", "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/COUNTERSTRIKE/"},
    {"CD-ROM",                    "legacy",     "/media/cdrom/"},
    {nullptr, nullptr, nullptr}
};
static const DataSource builtin_sources_legacy[] = {
    {"CD-ROM",                    "legacy",     "/media/cdrom/"},
    {"Steam CD1 (direct)",        "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/CD1/"},
    {"Steam Aftermath (direct)",  "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/AFTERMATH/"},
    {"Steam Counterstrike (dir)", "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/COUNTERSTRIKE/"},
    {"Steam CD1 (local)",         "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/CD1/"},
    {"Steam Aftermath (local)",   "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/AFTERMATH/"},
    {"Steam Counterstrike (loc)", "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/RED_ALERT/COUNTERSTRIKE/"},
    {nullptr, nullptr, nullptr}
};

/* ---- write-path state ---- */

#include <sys/stat.h>
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir_compat(p) _mkdir(p)
#else
#define mkdir_compat(p) mkdir((p), 0700)
#endif

static char s_save_path[1024] = {};
static char s_log_path[1024]  = {};

static void ensure_dir(const char* path) {
    /* Create parent directories recursively */
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char* p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir_compat(tmp);
            *p = '/';
        }
    }
    if (mkdir_compat(path) != 0 && errno != EEXIST) {
        fprintf(stderr, "WARNING: could not create directory: %s\n", path);
    }
}

const char* TD_Get_Save_Path(void) {
    if (s_save_path[0]) return s_save_path;
#ifdef __ANDROID__
    const char* base = SDL_GetAndroidInternalStoragePath();
    if (!base) base = ".";
    snprintf(s_save_path, sizeof(s_save_path), "%s/saves/", base);
#else
    const char* xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0]) {
        snprintf(s_save_path, sizeof(s_save_path), "%s/RedOps/saves/", xdg);
    } else {
        const char* home = getenv("HOME");
        if (!home) home = ".";
        snprintf(s_save_path, sizeof(s_save_path), "%s/.config/RedOps/saves/", home);
    }
#endif
    /* Strip trailing slash for mkdir, then restore */
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", s_save_path);
    int len = (int)strlen(tmp);
    if (len > 0 && tmp[len-1] == '/') tmp[len-1] = '\0';
    ensure_dir(tmp);
    return s_save_path;
}

const char* TD_Get_Log_Path(void) {
    if (s_log_path[0]) return s_log_path;
#ifdef __ANDROID__
    const char* base = SDL_GetAndroidInternalStoragePath();
    if (!base) base = ".";
    snprintf(s_log_path, sizeof(s_log_path), "%s/logs/", base);
#else
    const char* xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0]) {
        snprintf(s_log_path, sizeof(s_log_path), "%s/RedOps/logs/", xdg);
    } else {
        const char* home = getenv("HOME");
        if (!home) home = ".";
        snprintf(s_log_path, sizeof(s_log_path), "%s/.config/RedOps/logs/", home);
    }
#endif
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", s_log_path);
    int len = (int)strlen(tmp);
    if (len > 0 && tmp[len-1] == '/') tmp[len-1] = '\0';
    ensure_dir(tmp);
    return s_log_path;
}

/* ---- config state ---- */

static char  config_paths[32][1024];
static int   config_path_count = 0;
static bool  config_loaded = false;
static int   use_index = 0;
static bool  legacy_mode = false;
static char  android_data_path[1024] = {}; /* set via --data on Android */

/* ---- helpers ---- */

static void expand_path(const char* src, char* dst, int dst_size) {
    const char* home = getenv("HOME");
    if (!home) home = ".";
    if (src[0] == '~' && src[1] == '/') {
        snprintf(dst, dst_size, "%s%s", home, src + 1);
    } else {
        snprintf(dst, dst_size, "%s", src);
    }
}

/* ---- public API ---- */

void TD_Data_Set_Use_Index(int idx) { use_index = idx; }
void TD_Data_Set_Legacy_Mode(bool leg) { legacy_mode = leg; }
void TD_Data_Set_Android_Path(const char* path) {
    if (path) snprintf(android_data_path, sizeof(android_data_path), "%s", path);
}

void TD_Data_Load_Config(void) {
    const char* home = getenv("HOME");
    if (!home) return;
    char cfg_path[1024];
    snprintf(cfg_path, sizeof(cfg_path), "%s/.cnc_ra.cfg", home);

    FILE* f = fopen(cfg_path, "r");
    if (!f) return;

    config_loaded = true;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        int len = (int)strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
        if (len == 0 || line[0] == '#') continue;
        while (len > 0 && (line[len-1] == ' ' || line[len-1] == '\t')) line[--len] = '\0';
        if (len == 0) continue;
        if (config_path_count < 32) {
            expand_path(line, config_paths[config_path_count], sizeof(config_paths[0]));
            config_path_count++;
        }
    }
    fclose(f);
    fprintf(stderr, "Config: loaded %d paths from %s\n", config_path_count, cfg_path);
}

void TD_Setup_Data_Paths(void) {
    char expanded[1024];

#ifdef __ANDROID__
    auto add_data_root = [](const char* root) {
        if (!root || !*root) return;
        DIR* d = opendir(root);
        if (d) {
            struct dirent* ent;
            while ((ent = readdir(d)) != nullptr) {
                if (ent->d_name[0] == '.') continue;
                char sub[1024];
                snprintf(sub, sizeof(sub), "%s/%s/", root, ent->d_name);
                struct stat st;
                if (stat(sub, &st) == 0 && S_ISDIR(st.st_mode)) {
                    CDFileClass::Add_Search_Drive(sub);
                    ALOG("data source: %s", sub);
                }
            }
            closedir(d);
        }
        char root_sl[1024];
        snprintf(root_sl, sizeof(root_sl), "%s/", root);
        CDFileClass::Add_Search_Drive(root_sl);
        ALOG("data source: %s (root)", root);
    };

    const char* files_dir = SDL_GetAndroidInternalStoragePath();
    if (files_dir) {
        chdir(files_dir);
        ALOG("CWD set to: %s", files_dir);
    }

    /* If the launcher passed --data <path>, scan that directory (and its
    ** immediate subdirs) as the primary data source. This is the Uplink
    ** delivery path: filesDir/gamedata/ra/CD1/, /AFTERMATH/, etc. */
    if (android_data_path[0]) {
        ALOG("Using --data path: %s", android_data_path);
        add_data_root(android_data_path);
    } else {
        /* Fallback: scan filesDir directly (for manually pushed data) */
        if (files_dir) add_data_root(files_dir);
    }

    const char* ext = SDL_GetAndroidExternalStoragePath();
    if (ext) add_data_root(ext);
    add_data_root("/sdcard/RedOps/Red_Alert");
    ALOG("Android data search paths configured");
#else
    if (config_loaded) {
        for (int i = 0; i < config_path_count; i++) {
            if (use_index && use_index != i + 1) continue;
            CDFileClass::Add_Search_Drive((char*)config_paths[i]);
            fprintf(stderr, "  data: %s\n", config_paths[i]);
        }
    } else {
        const DataSource* sources = legacy_mode ? builtin_sources_legacy : builtin_sources_remastered;
        for (int i = 0; sources[i].path; i++) {
            if (use_index && use_index != i + 1) continue;
            expand_path(sources[i].path, expanded, sizeof(expanded));
            /* Accept RA data directories by any known signature file.
            ** REDALERT.MIX = main game; EXPAND.MIX = Counterstrike; EXPAND2.MIX = Aftermath.
            ** The expansion subdirs don't contain REDALERT.MIX, only their own MIX files.
            ** Do NOT use CONQUER.MIX — that file exists on CNC CD-ROMs too. */
            static const char* const markers[] = {
                "REDALERT.MIX", "EXPAND.MIX", "EXPAND2.MIX", nullptr
            };
            char check[1040];
            bool valid = false;
            for (int m = 0; markers[m] && !valid; m++) {
                snprintf(check, sizeof(check), "%s%s", expanded, markers[m]);
                FILE* f = fopen(check, "rb");
                if (f) { fclose(f); valid = true; }
            }
            if (valid) {
                CDFileClass::Add_Search_Drive(expanded);
                fprintf(stderr, "  data: %s\n", expanded);
            }
        }
    }
    CDFileClass::Add_Search_Drive((char*)"./");

    if (use_index)
        fprintf(stderr, "Using source #%d only\n", use_index);
    else
        fprintf(stderr, "Data search paths configured%s\n",
                config_loaded ? " (from config)" : " (builtin defaults)");
#endif
}

int TD_Data_List_Sources(void) {
    char expanded[1024], check[1040];

    fprintf(stderr, "Data sources:\n\n");

    if (config_loaded) {
        fprintf(stderr, "  (loaded from ~/.cnc_ra.cfg)\n\n");
        for (int i = 0; i < config_path_count; i++) {
            snprintf(check, sizeof(check), "%s/REDALERT.MIX", config_paths[i]);
            FILE* f = fopen(check, "rb");
            bool found = (f != nullptr);
            if (f) fclose(f);
            fprintf(stderr, "  %2d. [%s] %s\n", i + 1, found ? "OK" : "  ", config_paths[i]);
        }
    } else {
        fprintf(stderr, "  (no ~/.cnc_ra.cfg — using builtin defaults)\n\n");
        const DataSource* sources = legacy_mode ? builtin_sources_legacy : builtin_sources_remastered;
        static const char* const list_markers[] = {
            "REDALERT.MIX", "EXPAND.MIX", "EXPAND2.MIX", nullptr
        };
        for (int i = 0; sources[i].path; i++) {
            expand_path(sources[i].path, expanded, sizeof(expanded));
            const char* found_marker = nullptr;
            for (int m = 0; list_markers[m]; m++) {
                snprintf(check, sizeof(check), "%s%s", expanded, list_markers[m]);
                FILE* f = fopen(check, "rb");
                if (f) { fclose(f); found_marker = list_markers[m]; break; }
            }
            fprintf(stderr, "  %2d. [%s] %-28s %-12s %s\n",
                    i + 1, found_marker ? "OK" : "  ",
                    sources[i].label, sources[i].type, expanded);
        }
    }

    fprintf(stderr, "\n[OK] = REDALERT.MIX, EXPAND.MIX, or EXPAND2.MIX found\n"
                    "Use --use <index> to use only a specific source.\n");
    return 0;
}

void TD_Print_Help(const char* argv0) {
    fprintf(stderr,
        "Command & Conquer: Red Alert (SDL3 port)\n"
        "\n"
        "Usage: %s [options]\n"
        "\n"
        "Options:\n"
        "  --help           Show this help message\n"
        "  --list           List data sources and check for valid game data\n"
        "  --use <index>    Use only the specified data source (see --list)\n"
        "  --high           Lock to 640x400 (default: dynamic fullscreen)\n"
        "  --multi          Span all monitors (borderless, desktop bounding box)\n"
        "  --legacy         Use legacy 320x200 mode\n"
        "  --windowed       Run in a resizable window instead of fullscreen\n"
        "  --debug          Enable debug keys\n"
        "\n"
        "Data sources (searched in order):\n"
        "  1. ~/.cnc_ra.cfg (if present, replaces all defaults)\n"
        "  2. Legacy original CD (/media/cdrom)\n"
        "  3. Steam Remastered Collection (Red Alert)\n"
        "  4. Current directory\n"
        "\n"
        "Config file format (~/.cnc_ra.cfg):\n"
        "  One path per line. Lines starting with # are comments.\n"
        "  Paths starting with ~/ are expanded to $HOME/.\n"
        "\n"
        "Use --list to see which sources have valid game data.\n",
        argv0);
}
