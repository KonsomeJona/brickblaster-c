// idbfs-pre.js — persistent save folder for the web build (--pre-js).
//
// The game writes blaster.scr / blaster.usr to /save (src/paths.c). /save is
// an IDBFS mount: its files live in the browser's IndexedDB, so records and
// volumes survive a page reload. The run dependency holds main() back until
// the previous session's files have been copied in.
Module['preRun'] = Module['preRun'] || [];
if (typeof Module['preRun'] === 'function') Module['preRun'] = [Module['preRun']];
Module['preRun'].push(function () {
  FS.mkdir('/save');
  FS.mount(IDBFS, {}, '/save');
  addRunDependency('bb-idbfs');
  FS.syncfs(true, function (err) {
    if (err) console.warn('BrickBlaster: loading saves from IndexedDB failed', err);
    removeRunDependency('bb-idbfs');
  });
});
