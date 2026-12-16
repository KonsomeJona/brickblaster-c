#pragma once
/* paths.h — where the shipped data/ files are read and where saves go.
 *
 * The 1999 game kept Blaster.cfg, Blaster.scr and Blaster.usr in its own
 * folder (FILE.ASM Init_File builds every name from the program path). That
 * folder is not always writable today, so the port splits the two roles:
 *
 *  - shipped files (data/blaster.cfg, the default data/blaster.usr) are read
 *    from data/ in the game folder — APK assets on Android, the preloaded
 *    bundle on the web. Read them with raylib's LoadFileText/LoadFileData so
 *    the Android asset manager is used.
 *
 *  - saves (blaster.scr, blaster.usr) go to the first writable place:
 *      desktop : data/ next to the executable if it is writable, otherwise
 *                %APPDATA%\BrickBlaster (Windows),
 *                ~/Library/Application Support/BrickBlaster (macOS),
 *                $XDG_DATA_HOME/brickblaster or ~/.local/share/brickblaster;
 *      Android : the app's internal storage (ANativeActivity.internalDataPath);
 *      web     : /save, an IDBFS mount kept in the browser's IndexedDB
 *                (mounted and loaded before main() by web/idbfs-pre.js).
 */

/* Pick the save directory. Call once, after the working directory is set. */
void paths_init(void);

/* "data/<name>" — a shipped, read-only file. Returns a static buffer. */
const char *paths_shipped(const char *name);

/* "<save dir>/<name>" — where <name> is written. Returns a static buffer. */
const char *paths_save(const char *name);

/* The save directory chosen by paths_init (for logs and docs). */
const char *paths_save_dir(void);

/* Web: copy /save to IndexedDB after a write. No-op elsewhere. */
void paths_flush(void);
