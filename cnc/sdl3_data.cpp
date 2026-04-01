/*
 * sdl3_data.cpp — Game data source discovery and configuration.
 *
 * Handles ~/.cnc_td.cfg loading, builtin Steam/CD-ROM paths,
 * Android storage scanning, --list, and --help.
 */

#include <SDL3/SDL.h>
#include "function.h"
#include "sdl3_data.h"

#ifdef __ANDROID__
#include <android/log.h>
#include <dirent.h>
#include <functional>
#include <unistd.h>
#include <sys/stat.h>
#define ALOG(...) __android_log_print(ANDROID_LOG_INFO, "blueops_rts", __VA_ARGS__)
#endif

/* ---- data source table ---- */

struct DataSource {
    const char* label;
    const char* type;
    const char* path;
};

static const DataSource builtin_sources[] = {
    {"CD-ROM",              "legacy",     "/media/cdrom/"},
    {"Steam CD1 (direct)",  "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/TIBERIAN_DAWN/CD1/"},
    {"Steam CD2 (direct)",  "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/TIBERIAN_DAWN/CD2/"},
    {"Steam CD3 (direct)",  "remastered", "~/steamapps/common/CnCRemastered/Data/CNCDATA/TIBERIAN_DAWN/CD3/"},
    {"Steam CD1 (local)",   "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/TIBERIAN_DAWN/CD1/"},
    {"Steam CD2 (local)",   "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/TIBERIAN_DAWN/CD2/"},
    {"Steam CD3 (local)",   "remastered", "~/.local/share/Steam/steamapps/common/CnCRemastered/Data/CNCDATA/TIBERIAN_DAWN/CD3/"},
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
    if (mkdir_compat(path) != 0 && errno != EEXIST) {
        fprintf(stderr, "WARNING: could not create directory: %s\n", path);
    }
}

static void ensure_dir_tree(const char* path) {
    char tmp[1024];
    size_t len = strlen(path);

    if (len >= sizeof(tmp)) {
        fprintf(stderr, "WARNING: directory path too long: %s\n", path);
        return;
    }

    snprintf(tmp, sizeof(tmp), "%s", path);

    if (len > 0 && tmp[len - 1] == '/') {
        tmp[len - 1] = '\0';
    }

    for (char* p = tmp + 1; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            ensure_dir(tmp);
            *p = '/';
        }
    }

    ensure_dir(tmp);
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
        snprintf(s_save_path, sizeof(s_save_path), "%s/GreenOps/saves/", xdg);
    } else {
        const char* home = getenv("HOME");
        if (!home) home = ".";
        snprintf(s_save_path, sizeof(s_save_path), "%s/.config/GreenOps/saves/", home);
    }
#endif
    ensure_dir_tree(s_save_path);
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
        snprintf(s_log_path, sizeof(s_log_path), "%s/GreenOps/logs/", xdg);
    } else {
        const char* home = getenv("HOME");
        if (!home) home = ".";
        snprintf(s_log_path, sizeof(s_log_path), "%s/.config/GreenOps/logs/", home);
    }
#endif
    ensure_dir_tree(s_log_path);
    return s_log_path;
}

/* ---- config state ---- */

static char  config_paths[32][1024];
static int   config_path_count = 0;
static bool  config_loaded = false;
static int   use_index = 0;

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

void TD_Data_Load_Config(void) {
    const char* home = getenv("HOME");
    if (!home) return;
    char cfg_path[1024];
    snprintf(cfg_path, sizeof(cfg_path), "%s/.cnc_td.cfg", home);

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
    /* Recursively add directories as search paths (up to 2 levels deep).
     * This handles gamedata/CD1/, gamedata/CD2/ etc. */
    std::function<void(const char*, int)> add_data_tree = [&](const char* path, int depth) {
        if (!path || !*path) return;
        DIR* d = opendir(path);
        if (d) {
            struct dirent* ent;
            while ((ent = readdir(d)) != nullptr) {
                if (ent->d_name[0] == '.') continue;
                char sub[1024];
                snprintf(sub, sizeof(sub), "%s/%s", path, ent->d_name);
                struct stat st;
                if (stat(sub, &st) == 0 && S_ISDIR(st.st_mode)) {
                    CDFileClass::Add_Search_Drive(sub);
                    ALOG("data source: %s/", sub);
                    if (depth > 0) add_data_tree(sub, depth - 1);
                }
            }
            closedir(d);
        }
        CDFileClass::Add_Search_Drive((char*)path);
        ALOG("data source: %s (root)", path);
    };
    auto add_data_root = [&](const char* root) { add_data_tree(root, 1); };

    const char* files_dir = SDL_GetAndroidInternalStoragePath();
    if (files_dir) {
        add_data_root(files_dir);
        chdir(files_dir);
        ALOG("CWD set to: %s", files_dir);
    }
    const char* ext = SDL_GetAndroidExternalStoragePath();
    if (ext) add_data_root(ext);
    add_data_root("/sdcard/BlueOps/CnC_TD");
    ALOG("Android data search paths configured");
#else
    if (config_loaded) {
        for (int i = 0; i < config_path_count; i++) {
            if (use_index && use_index != i + 1) continue;
            CDFileClass::Add_Search_Drive((char*)config_paths[i]);
            fprintf(stderr, "  data: %s\n", config_paths[i]);
        }
    } else {
        for (int i = 0; builtin_sources[i].path; i++) {
            if (use_index && use_index != i + 1) continue;
            expand_path(builtin_sources[i].path, expanded, sizeof(expanded));
            CDFileClass::Add_Search_Drive(expanded);
            fprintf(stderr, "  data: %s\n", expanded);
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
        fprintf(stderr, "  (loaded from ~/.cnc_td.cfg)\n\n");
        for (int i = 0; i < config_path_count; i++) {
            snprintf(check, sizeof(check), "%s/CONQUER.MIX", config_paths[i]);
            FILE* f = fopen(check, "rb");
            bool found = (f != nullptr);
            if (f) fclose(f);
            fprintf(stderr, "  %2d. [%s] %s\n", i + 1, found ? "OK" : "  ", config_paths[i]);
        }
    } else {
        fprintf(stderr, "  (no ~/.cnc_td.cfg — using builtin defaults)\n\n");
        for (int i = 0; builtin_sources[i].path; i++) {
            expand_path(builtin_sources[i].path, expanded, sizeof(expanded));
            snprintf(check, sizeof(check), "%s/CONQUER.MIX", expanded);
            FILE* f = fopen(check, "rb");
            bool found = (f != nullptr);
            if (f) fclose(f);
            fprintf(stderr, "  %2d. [%s] %-22s %-12s %s\n",
                    i + 1, found ? "OK" : "  ",
                    builtin_sources[i].label, builtin_sources[i].type, expanded);
        }
    }

    fprintf(stderr, "\n[OK] = CONQUER.MIX found (valid game data)\n"
                    "Use --use <index> to use only a specific source.\n");
    return 0;
}

void TD_Print_Help(const char* argv0) {
    fprintf(stderr,
        "Command & Conquer: Tiberian Dawn (SDL3 port)\n"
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
        "  --debug          Enable debug keys (F=pathfind grid, F5=path overlay, etc.)\n"
        "\n"
        "Keyboard:\n"
        "  Alt+Enter        Toggle fullscreen\n"
        "  Escape           Skip VQA / back\n"
        "\n"
        "Debug keys (--debug mode):\n"
        "  F                Toggle pathfinding passability grid\n"
        "  F4               Toggle fog of war\n"
        "  F5               Toggle path overlay on selected units\n"
        "  Delete           Delete selected object\n"
        "  Alt+W            Instant win\n"
        "  Alt+L            Instant lose\n"
        "\n"
        "Data sources (searched in order):\n"
        "  1. ~/.cnc_td.cfg (if present, replaces all defaults)\n"
        "  2. Legacy original CD (/media/cdrom)\n"
        "  3. Steam Remastered Collection\n"
        "  4. Current directory\n"
        "\n"
        "Config file format (~/.cnc_td.cfg):\n"
        "  One path per line. Lines starting with # are comments.\n"
        "  Paths starting with ~/ are expanded to $HOME/.\n"
        "\n"
        "Use --list to see which sources have valid game data.\n",
        argv0);
}
