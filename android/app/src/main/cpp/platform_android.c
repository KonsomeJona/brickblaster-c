#include "platform_android.h"
#include <android_native_app_glue.h>
#include <raylib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

extern struct android_app *GetAndroidApp(void);
static int s_pc;
static int s_pause_requested;
static void (*s_app_command)(struct android_app *, int32_t);
static void (*s_lifecycle_handler)(int);

/* Called on the native event thread, including while raylib blocks waiting
 * for focus. Latch the pause so a lost/gained focus pair in one poll cannot
 * resume a live ball before the player explicitly resumes. */
static void app_command(struct android_app *app, int32_t command)
{
    if (command == APP_CMD_PAUSE || command == APP_CMD_LOST_FOCUS) {
        s_pause_requested = 1;
        if (s_lifecycle_handler) s_lifecycle_handler(0);
    }
    if (s_app_command) s_app_command(app, command);
    if ((command == APP_CMD_GAINED_FOCUS || command == APP_CMD_RESUME) &&
        app->activityState == APP_CMD_RESUME && IsWindowFocused() && s_lifecycle_handler)
        s_lifecycle_handler(1);
}

void platform_android_init(void)
{
    struct android_app *app = GetAndroidApp();
    if (!app || !app->activity) return;

    /* Plain stdio saves are relative to this private writable directory.
     * raylib's packaged asset reads still use AAssetManager. */
    if (chdir(app->activity->internalDataPath) != 0 ||
        (mkdir("data", 0700) != 0 && errno != EEXIST))
        TraceLog(LOG_ERROR, "ANDROID: Cannot prepare private save directory");

    JavaVM *vm = app->activity->vm;
    JNIEnv *env = NULL;
    int attached = ((*vm)->GetEnv(vm, (void **)&env, JNI_VERSION_1_6) == JNI_EDETACHED);
    if (attached && (*vm)->AttachCurrentThread(vm, &env, NULL) != JNI_OK) return;
    if (env) {
        jclass cls = (*env)->GetObjectClass(env, app->activity->clazz);
        jmethodID method = cls ? (*env)->GetStaticMethodID(env, cls, "jniIsPlayGamesPc", "()Z") : NULL;
        if (method) s_pc = (*env)->CallStaticBooleanMethod(env, cls, method);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
            TraceLog(LOG_ERROR, "ANDROID: PC environment detection failed");
        }
        if (cls) (*env)->DeleteLocalRef(env, cls);
    }
    if (attached) (*vm)->DetachCurrentThread(vm);

    s_app_command = app->onAppCmd;
    app->onAppCmd = app_command;
}

int platform_is_play_games_pc(void) { return s_pc; }

void platform_android_set_lifecycle_handler(void (*handler)(int))
{
    s_lifecycle_handler = handler;
}

int platform_android_consume_pause(void)
{
    int requested = s_pause_requested;
    s_pause_requested = 0;
    return requested;
}
