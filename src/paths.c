/* paths.c — shipped data/ files vs. writable save directory. See paths.h. */

#include "paths.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if defined(_WIN32)
  #include <direct.h>
  #define BB_MKDIR(p) _mkdir(p)
#else
  #include <sys/types.h>
  #define BB_MKDIR(p) mkdir((p), 0755)
#endif

#if defined(PLATFORM_WEB)
  #include <emscripten/emscripten.h>
#endif

#if defined(PLATFORM_ANDROID)
  #include <android/native_activity.h>
  extern struct android_app *GetAndroidApp(void);
#endif

static char s_save_dir[512] = "data";

#if !defined(PLATFORM_ANDROID) && !defined(PLATFORM_WEB)
/* 1 if a file can be created in `dir` (the probe is removed again). */
static int dir_writable(const char *dir) {
    char probe[600];
    snprintf(probe, sizeof(probe), "%s/.bb_write_test", dir);
    FILE *f = fopen(probe, "wb");
    if (!f) return 0;
    fclose(f);
    remove(probe);
    return 1;
}

/* mkdir -p: create every missing component of `path`. */
static void make_dirs(const char *path) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/' || *p == '\\') {
            char c = *p;
            *p = 0;
            BB_MKDIR(tmp);
            *p = c;
        }
    }
    BB_MKDIR(tmp);
}

/* Per-user data folder, or "" when the environment gives none. */
static void user_dir(char *out, size_t n) {
    out[0] = 0;
#if defined(_WIN32)
    const char *base = getenv("APPDATA");
    if (base && *base) snprintf(out, n, "%s\\BrickBlaster", base);
#elif defined(__APPLE__)
    const char *home = getenv("HOME");
    if (home && *home)
        snprintf(out, n, "%s/Library/Application Support/BrickBlaster", home);
#else
    const char *xdg  = getenv("XDG_DATA_HOME");
    const char *home = getenv("HOME");
    if (xdg && *xdg)        snprintf(out, n, "%s/brickblaster", xdg);
    else if (home && *home) snprintf(out, n, "%s/.local/share/brickblaster", home);
#endif
}
#endif

void paths_init(void) {
#if defined(PLATFORM_WEB)
    /* web/idbfs-pre.js mounts IDBFS here and loads it before main() runs. */
    snprintf(s_save_dir, sizeof(s_save_dir), "/save");
#elif defined(PLATFORM_ANDROID)
    /* Same layout as the other compat structs in this repo (i18n.c,
     * input_wear.c): the 4th field of android_app is the ANativeActivity. */
    struct { void *userData; void *onAppCmd; void *onInputEvent;
             ANativeActivity *activity; } *app = (void *)GetAndroidApp();
    if (app && app->activity && app->activity->internalDataPath) {
        snprintf(s_save_dir, sizeof(s_save_dir), "%s",
                 app->activity->internalDataPath);
        BB_MKDIR(s_save_dir);
    }
#else
    /* The game folder first, like 1999 (the CWD is the exe folder when the
     * archive layout is found there, see main.c). Only when the CWD really is
     * a game folder (assets/ present): otherwise no data/ is created in
     * whatever folder the binary was started from. */
    if (DirectoryExists("assets")) {
        BB_MKDIR("data");
        if (dir_writable("data")) {
            snprintf(s_save_dir, sizeof(s_save_dir), "data");
            return;
        }
    }
    char dir[512];
    user_dir(dir, sizeof(dir));
    if (dir[0]) {
        make_dirs(dir);
        if (dir_writable(dir)) {
            snprintf(s_save_dir, sizeof(s_save_dir), "%s", dir);
            return;
        }
    }
    /* Nothing writable: keep data/ (saves fail as before, the game runs). */
    snprintf(s_save_dir, sizeof(s_save_dir), "data");
    TraceLog(LOG_WARNING, "paths: no writable save folder, scores will not be kept");
#endif
}

const char *paths_shipped(const char *name) {
    static char buf[600];
    snprintf(buf, sizeof(buf), "data/%s", name);
    return buf;
}

const char *paths_save(const char *name) {
    static char buf[600];
    snprintf(buf, sizeof(buf), "%s/%s", s_save_dir, name);
    return buf;
}

const char *paths_save_dir(void) {
    return s_save_dir;
}

void paths_flush(void) {
#if defined(PLATFORM_WEB)
    EM_ASM(
        FS.syncfs(false, function (err) {
            if (err) console.warn('BrickBlaster: saving to IndexedDB failed', err);
        });
    );
#endif
}
