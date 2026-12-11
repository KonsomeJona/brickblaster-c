# Google Play Games on PC

The Android app includes a native `x86_64` build for Google Play Games on PC.
The same APK supports phones and tablets. This is the Android version running
in Google's PC environment; the standalone Windows executable is built separately
by the root CMake project.

The shared APK now requires Android 7.0/API 24 (previously API 21), matching the
Input SDK's declared minimum.

## Integration

- Detects `com.google.android.play.feature.HPE_EXPERIENCE` before the native
  game thread starts. On PC, hides touch buttons, disables tilt and vibration,
  and enables mouse hover movement independently of the mobile drag preference.
- Registers the Input SDK 1.1.1-beta controls reference and unregisters it when
  the activity is destroyed. Labels live in `res/values/play_games_input.xml`.
  Bindings are fixed; the overlay does not advertise remapping.
- Patches the pinned raylib 5.0 Android backend to translate physical keyboard
  keys, populate the high-score character queue, handle physical mouse buttons
  and hover separately from touch, and advance their state once per frame.
  The patch applies only to the fetched Android dependency. Desktop/web raylib
  sources are unchanged. A mismatched upstream source fails configuration.
- Latches a pause on Android pause/focus loss, clears held input, mutes audio
  while unfocused, and requires an explicit resume after returning to gameplay.
- Saves scores and volume settings on suspension as well as normal exit.
  Private `files/data/` storage also holds editor levels; no storage permission
  is required. These are local saves, not cloud synchronization.

The implementation follows Google's [PC compatibility guide](https://developer.android.com/games/playgames/pc-compatibility)
and [Input SDK integration guide](https://developer.android.com/games/playgames/input-sdk-start).

## Build and automated checks

```bash
cd android
./gradlew assembleDebug testDebugUnitTest
# app/build/outputs/apk/debug/app-debug.apk
```

Use JDK 17, NDK `26.1.10909125`, Android SDK 34 and CMake `3.22.1` as pinned in
the project. No Google project ID or credentials are needed for the Input SDK.
Release signing uses the existing local keystore configuration.

The Android workflow runs the overlay's Java tests, tests the patched native
input and lifecycle callbacks with synthetic Android events, and checks that
the APK contains an x86-64 ELF library. Native regression checks cover focus
and resume ordering, clearing held input, staying suspended on looper wakeups,
and exiting when Android destroys a background activity. The desktop headless
tests also cover PC versus phone input polling:

```bash
cmake -B build-test -DBUILD_TESTS=ON
cmake --build build-test --target bb_tests bb_pc_input_tests
ctest --test-dir build-test --output-on-failure
```

## Runtime acceptance on a supported Windows PC

Install the [Google Play Games developer emulator](https://developer.android.com/games/playgames/emulator).
Connect ADB to the port shown by that emulator (commonly `localhost:6520`).
Select its serial explicitly if other devices are connected:

```bash
adb connect localhost:6520
adb -s localhost:6520 shell pm list features
# Must include com.google.android.play.feature.HPE_EXPERIENCE
adb -s localhost:6520 install -r app/build/outputs/apk/debug/app-debug.apk
adb -s localhost:6520 shell am start -n me.takohi.brickblaster/.BrickBlasterActivity
adb -s localhost:6520 shell dumpsys input_mapping_service --get me.takohi.brickblaster
```

Verify these behaviors before considering PC runtime support validated:

1. The game boots with its graphics and music, and no touch buttons. Hover does
   not select menus or fire. Mouse movement controls the paddle; a stationary
   mouse lets the left/right arrows control it. Space and left click launch/fire.
2. Menus work with arrows, Enter and mouse clicks. P pauses/resumes. Escape
   pauses during play and exits from the pause/ready screens. Player 2's Q/D/F
   keys work in keyboard mode without moving player 1.
3. The Shift+Tab controls overlay lists the game bindings without SDK errors.
   Opening it during live play pauses the game. Closing it leaves play paused
   until the player resumes. Test Alt+Tab, minimize/restore, and releasing a
   held direction or mouse button while outside the game.
4. Resize and switch fullscreen/windowed mode. The whole 640×480 canvas stays
   visible and pointer hit positions remain aligned, including letterbox bars.
5. Enter a high-score name with letters/digits, change music volume, edit/save/
   reload a level, then background and restart the game. Verify local data
   survives. A debug build permits `adb shell run-as me.takohi.brickblaster ls files/data`.
6. Repeat boot, touch/drag controls, tilt and pause on a phone build to check
   that runtime PC detection did not change the mobile controls.

Runtime acceptance remains pending until performed on the actual Google Play
Games environment. Automated tests and an APK build do not establish emulator
playability or Play Console approval. Publishing, Play Games Services sign-in,
achievements, leaderboards and cloud saves are separate integrations.
