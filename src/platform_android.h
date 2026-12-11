#ifndef BB_PLATFORM_ANDROID_H
#define BB_PLATFORM_ANDROID_H

#if defined(PLATFORM_ANDROID)
void platform_android_init(void);
void platform_android_set_lifecycle_handler(void (*handler)(int active));
int platform_is_play_games_pc(void);
int platform_android_consume_pause(void);
#else
static inline int platform_is_play_games_pc(void) { return 0; }
#endif

#endif
