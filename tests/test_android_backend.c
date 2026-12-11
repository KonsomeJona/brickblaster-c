/* Compile the patched raylib callback itself, with synthetic NDK events. */
#include <android/input.h>
#include <raylib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#define MAX_KEYBOARD_KEYS 512
#define MAX_KEY_PRESSED_QUEUE 16
#define MAX_CHAR_PRESSED_QUEUE 16
#define MAX_TOUCH_POINTS 8
#define MAX_MOUSE_BUTTONS 8
static struct {
    struct { struct { int width, height; } screen, display, render, currentFbo;
        Vector2 renderOffset; unsigned int flags; bool shouldClose; } Window;
    struct {
        struct { unsigned char currentKeyState[512], previousKeyState[512], keyRepeatInFrame[512];
            int keyPressedQueue[16], keyPressedQueueCount, charPressedQueue[16], charPressedQueueCount; } Keyboard;
        struct { Vector2 currentPosition, previousPosition, currentWheelMove, previousWheelMove; unsigned char currentButtonState[8], previousButtonState[8]; } Mouse;
        struct { Vector2 position[8]; int pointId[8], pointCount; unsigned char currentTouchState[8], previousTouchState[8]; } Touch;
        struct { int lastButtonPressed; bool ready[4]; float axisState[4][8]; unsigned char currentButtonState[4][32]; } Gamepad;
    } Input;
} CORE;
/* Graphics are outside this test; compile the complete lifecycle switch so
 * duplicate/missing command cases cannot hide behind the input-only harness. */
enum { APP_CMD_INPUT_CHANGED, APP_CMD_INIT_WINDOW, APP_CMD_TERM_WINDOW,
    APP_CMD_WINDOW_RESIZED, APP_CMD_WINDOW_REDRAW_NEEDED, APP_CMD_CONTENT_RECT_CHANGED,
    APP_CMD_GAINED_FOCUS, APP_CMD_LOST_FOCUS, APP_CMD_CONFIG_CHANGED,
    APP_CMD_LOW_MEMORY, APP_CMD_START, APP_CMD_RESUME, APP_CMD_SAVE_STATE,
    APP_CMD_PAUSE, APP_CMD_STOP, APP_CMD_DESTROY };
struct android_app { int destroyRequested; void *window; };
struct android_poll_source { void (*process)(struct android_app *, struct android_poll_source *); };
static struct { bool appEnabled, contextRebindRequired; int device, config, surface, context;
    struct android_app *app; struct android_poll_source *source; } platform;
typedef int EGLint;
#define EGL_NATIVE_VISUAL_ID 0
#define EGL_NO_DISPLAY 0
#define EGL_NO_SURFACE 0
#define EGL_NO_CONTEXT 0
#define eglGetConfigAttrib(...) ((void)0)
#define ANativeWindow_setBuffersGeometry(...) ((void)0)
#define eglCreateWindowSurface(...) 1
#define eglMakeCurrent(...) ((void)0)
#define eglDestroySurface(...) ((void)0)
#define ANativeWindow_getWidth(...) 640
#define ANativeWindow_getHeight(...) 480
#define InitGraphicsDevice() ((void)0)
#define rlglInit(...) ((void)0)
#define SetupViewport(...) ((void)0)
#define InitTimer() ((void)0)
#define SetRandomSeed(...) ((void)0)
static int poll_results[8], poll_count, poll_index;
static struct android_poll_source queued_source;
int ALooper_pollOnce(int timeout, int *fd, int *events, void **data) {
    (void)timeout; (void)fd; (void)events;
    if (poll_count == 0) return ALOOPER_POLL_TIMEOUT;
    assert(poll_index < poll_count); // Catch a blocked loop after destruction.
    int result = poll_results[poll_index++];
    *data = result >= 0 ? &queued_source : NULL;
    return result;
}
struct AInputEvent { int type, source, action, key, buttons, repeat, meta; float x, y; };
int32_t AInputEvent_getType(const AInputEvent *e) { return e->type; }
int32_t AInputEvent_getSource(const AInputEvent *e) { return e->source; }
int32_t AKeyEvent_getKeyCode(const AInputEvent *e) { return e->key; }
int32_t AKeyEvent_getAction(const AInputEvent *e) { return e->action; }
int32_t AKeyEvent_getRepeatCount(const AInputEvent *e) { return e->repeat; }
int32_t AKeyEvent_getMetaState(const AInputEvent *e) { return e->meta; }
int32_t AMotionEvent_getAction(const AInputEvent *e) { return e->action; }
int32_t AMotionEvent_getButtonState(const AInputEvent *e) { return e->buttons; }
size_t AMotionEvent_getPointerCount(const AInputEvent *e) { (void)e; return 1; }
int32_t AMotionEvent_getPointerId(const AInputEvent *e, size_t i) { (void)e; return (int)i; }
float AMotionEvent_getX(const AInputEvent *e, size_t i) { (void)i; return e->x; }
float AMotionEvent_getY(const AInputEvent *e, size_t i) { (void)i; return e->y; }
float AMotionEvent_getAxisValue(const AInputEvent *e, int32_t a, size_t i) { (void)e; (void)a; (void)i; return 0; }
static GamepadButton AndroidTranslateGamepadButton(int key) { (void)key; return GAMEPAD_BUTTON_UNKNOWN; }
#include BB_ANDROID_CALLBACK

static void regain_focus(struct android_app *app, struct android_poll_source *source) {
    (void)source;
    AndroidCommandCallback(app, APP_CMD_GAINED_FOCUS);
}

static void destroy_activity(struct android_app *app, struct android_poll_source *source) {
    (void)source;
    app->destroyRequested = 1;
}

int main(void) {
    struct android_app app = {0};
    platform.app = &app;
    AndroidCommandCallback(&app, APP_CMD_RESUME);
    assert(!platform.appEnabled);
    AndroidCommandCallback(&app, APP_CMD_GAINED_FOCUS);
    assert(platform.appEnabled);
    CORE.Input.Keyboard.currentKeyState[KEY_LEFT] = 1;
    CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_LEFT] = 1;
    CORE.Input.Touch.pointCount = 1;
    AndroidCommandCallback(&app, APP_CMD_PAUSE);
    assert(!platform.appEnabled);
    assert(!CORE.Input.Keyboard.currentKeyState[KEY_LEFT]);
    assert(!CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_LEFT]);
    assert(!CORE.Input.Touch.pointCount);
    AndroidCommandCallback(&app, APP_CMD_GAINED_FOCUS);
    assert(!platform.appEnabled); // Focus alone cannot resume a paused activity.
    AndroidCommandCallback(&app, APP_CMD_RESUME);
    assert(platform.appEnabled);
    AndroidCommandCallback(&app, APP_CMD_LOST_FOCUS);
    assert(!platform.appEnabled && (CORE.Window.flags & FLAG_WINDOW_UNFOCUSED));
    AndroidCommandCallback(&app, APP_CMD_RESUME);
    assert(!platform.appEnabled); // Resume alone cannot restore window focus.
    AndroidCommandCallback(&app, APP_CMD_GAINED_FOCUS);
    assert(platform.appEnabled && !(CORE.Window.flags & FLAG_WINDOW_UNFOCUSED));
    AInputEvent e = { .type=AINPUT_EVENT_TYPE_MOTION, .source=AINPUT_SOURCE_MOUSE,
        .action=AMOTION_EVENT_ACTION_HOVER_MOVE, .x=400, .y=250 };
    assert(AndroidInputCallback(NULL, &e) == 1);
    assert(CORE.Input.Mouse.currentPosition.x == 400);
    assert(!CORE.Input.Touch.pointCount && !CORE.Input.Touch.currentTouchState[0]);
    assert(!CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_LEFT]);
    e.action = AMOTION_EVENT_ACTION_DOWN; e.buttons = AMOTION_EVENT_BUTTON_PRIMARY;
    AndroidInputCallback(NULL, &e);
    assert(CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_LEFT]);
    e.action = AMOTION_EVENT_ACTION_UP; e.buttons = 0;
    AndroidInputCallback(NULL, &e);
    assert(!CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_LEFT]);
    e.buttons = AMOTION_EVENT_BUTTON_SECONDARY;
    AndroidInputCallback(NULL, &e);
    assert(CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_RIGHT]);
    e.action = AMOTION_EVENT_ACTION_CANCEL;
    AndroidInputCallback(NULL, &e);
    assert(!CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_RIGHT]);

    e = (AInputEvent){ .type=AINPUT_EVENT_TYPE_KEY, .source=AINPUT_SOURCE_KEYBOARD,
        .action=AKEY_EVENT_ACTION_DOWN, .key=AKEYCODE_DPAD_LEFT };
    AndroidInputCallback(NULL, &e);
    assert(CORE.Input.Keyboard.currentKeyState[KEY_LEFT]);
    assert(CORE.Input.Keyboard.keyPressedQueue[0] == KEY_LEFT);
    e.repeat = 1;
    AndroidInputCallback(NULL, &e);
    assert(CORE.Input.Keyboard.keyPressedQueueCount == 1);
    assert(CORE.Input.Keyboard.keyRepeatInFrame[KEY_LEFT]);
    e.action = AKEY_EVENT_ACTION_UP;
    AndroidInputCallback(NULL, &e);
    assert(!CORE.Input.Keyboard.currentKeyState[KEY_LEFT]);
    e.action = AKEY_EVENT_ACTION_DOWN; e.key = AKEYCODE_A; e.repeat = 0;
    AndroidInputCallback(NULL, &e);
    assert(CORE.Input.Keyboard.charPressedQueue[0] == 'a');
    // Invalid keycodes must never index the key arrays or overflow queues.
    e.key = 1000000;
    AndroidInputCallback(NULL, &e);
    assert(CORE.Input.Keyboard.keyPressedQueueCount == 2);
    e.key = AKEYCODE_A;
    for (int i = 0; i < 100; i++) {
        e.action = AKEY_EVENT_ACTION_UP; AndroidInputCallback(NULL, &e);
        e.action = AKEY_EVENT_ACTION_DOWN; AndroidInputCallback(NULL, &e);
    }
    assert(CORE.Input.Keyboard.keyPressedQueueCount == MAX_KEY_PRESSED_QUEUE);
    assert(CORE.Input.Keyboard.charPressedQueueCount == MAX_CHAR_PRESSED_QUEUE);
    // Real touch remains available to the phone build.
    CORE.Window.screen.width = CORE.Window.display.width = 640;
    CORE.Window.screen.height = CORE.Window.display.height = 480;
    e = (AInputEvent){ .type=AINPUT_EVENT_TYPE_MOTION, .source=AINPUT_SOURCE_TOUCHSCREEN,
        .action=AMOTION_EVENT_ACTION_DOWN, .x=100, .y=200 };
    AndroidInputCallback(NULL, &e);
    assert(CORE.Input.Touch.pointCount == 1 && CORE.Input.Touch.currentTouchState[0]);
    CORE.Input.Mouse.currentButtonState[MOUSE_BUTTON_LEFT] = 1;
    CORE.Input.Keyboard.currentKeyState[KEY_LEFT] = 1;
    PollInputEvents();
    assert(CORE.Input.Keyboard.previousKeyState[KEY_LEFT]); // raylib keys exceed 260
    assert(CORE.Input.Mouse.previousButtonState[MOUSE_BUTTON_LEFT]);
    assert(CORE.Input.Mouse.previousPosition.x == CORE.Input.Mouse.currentPosition.x);
    assert(CORE.Input.Keyboard.keyPressedQueueCount == 0);
    assert(CORE.Input.Keyboard.charPressedQueueCount == 0);
    // A looper wake is not a resume: keep waiting until actual focus returns.
    AndroidCommandCallback(&app, APP_CMD_LOST_FOCUS);
    poll_results[0] = ALOOPER_POLL_WAKE;
    poll_results[1] = 1;
    poll_results[2] = ALOOPER_POLL_TIMEOUT;
    poll_count = 3; poll_index = 0;
    queued_source.process = regain_focus;
    PollInputEvents();
    assert(platform.appEnabled && poll_index == 3);

    // Destruction while backgrounded must terminate the loop without drawing.
    AndroidCommandCallback(&app, APP_CMD_LOST_FOCUS);
    poll_results[0] = 1;
    poll_count = 1; poll_index = 0;
    queued_source.process = destroy_activity;
    PollInputEvents();
    assert(CORE.Window.shouldClose && poll_index == 1);
    puts("Android backend event tests passed");
    return 0;
}
