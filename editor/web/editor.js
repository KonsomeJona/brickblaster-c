/* Browser files are handed to the converted C editor, which owns the document. */
window.Module = {
    canvas: document.getElementById('canvas'),
    print: text => console.log(text),
    printErr: text => console.error(text),
    onAbort: () => { document.getElementById('status').textContent = 'Le chargement a échoué. Rechargez la page.'; },
};
window.BrickEditor = (() => {
    'use strict';
    const $ = id => document.getElementById(id);
    const say = text => { $('status').textContent = text; };
    const call = (name, result, types = [], args = []) => Module.ccall(name, result, types, args);
    const state = field => Module.editorReady ? call('bb_state', 'number', ['number'], [field]) : -1;
    const focus = () => Module.canvas.focus({preventScroll: true});
    const hasCanvasFocus = () => document.activeElement === Module.canvas && !$('share-dialog').open;
    function requireReady() {
        if (!Module.editorReady) throw Error('L’éditeur est encore en cours de chargement.');
    }
    function confirmReplace() {
        requireReady();
        return !state(0) || window.confirm('Remplacer le dessin modifié ? Téléchargez-le d’abord si vous souhaitez le conserver.');
    }
    function command(number) { requireReady(); call('bb_command', null, ['number'], [number]); focus(); update(); }
    function update() {
        if (!Module.editorReady) return;
        $('level-number').textContent = `${String(state(1) + 1).padStart(2, '0')} / ${String(state(2)).padStart(2, '0')}${state(0) ? ' *' : ''}`;
        $('previous').disabled = state(1) <= 0;
        $('next').disabled = state(1) + 1 >= state(2);
        $('append').disabled = state(2) >= 80;
        $('test').textContent = state(3) ? 'Revenir au dessin' : 'Tester dans l’éditeur';
        $('pause').disabled = $('restart').disabled = !state(3);
        $('pause').textContent = state(6) ? 'Reprendre' : 'Pause';
        $('world').value = String(state(4));
        $('difficulty').value = String(state(5));
    }
    function getExport(bank = false, markSaved = false) {
        requireReady();
        const file = call('bb_export', 'string', ['number'], [bank ? (markSaved ? 1 : 2) : 0]);
        if (!file) throw Error(call('bb_error', 'string'));
        return {name: file.split('/').pop(), bytes: Module.FS.readFile(file)};
    }
    function saveBytes(bytes, name) {
        const url = URL.createObjectURL(new Blob([bytes], {type: 'application/octet-stream'}));
        const link = document.createElement('a');
        link.href = url; link.download = name;
        document.body.append(link); link.click(); link.remove();
        setTimeout(() => URL.revokeObjectURL(url), 30000);
    }
    function download(bank = false) {
        try {
            const file = getExport(Boolean(bank), true);
            saveBytes(file.bytes, file.name);
            say(`${file.name} proposé en téléchargement (${file.bytes.length} octets).`);
            focus(); update();
        } catch (error) { say(error.message); }
    }
    async function importBytes(bytes, name, world = null, difficulty = null) {
        requireReady();
        if (![390, 31200].includes(bytes.length) || bytes[0] === 255)
            throw Error('Choisissez un niveau de 390 octets ou un monde de 31 200 octets.');
        if (!confirmReplace()) { focus(); return false; }
        const match = /\.lv([012])$/i.exec(name);
        const selected = world === null ? (match ? Number(match[1]) : state(4)) : world;
        const file = '/incoming-level';
        Module.FS.writeFile(file, bytes);
        try {
            if (!call('bb_import', 'number', ['string', 'number'], [file, selected]))
                throw Error(call('bb_error', 'string'));
        } finally { Module.FS.unlink(file); }
        if (difficulty !== null) call('bb_options', null, ['number', 'number'], [selected, difficulty]);
        say(`${name} importé. ${state(2)} niveau(x) dans le monde.`);
        update(); focus(); return true;
    }
    async function importFile(file) {
        if (!file) return;
        try {
            if (![390, 31200].includes(file.size)) throw Error('Ce fichier n’a pas la taille d’un niveau ou d’un monde Brick Blaster.');
            await importBytes(new Uint8Array(await file.arrayBuffer()), file.name);
        } catch (error) { say(error.message); }
    }
    function requestImport() { $('import-file').value = ''; $('import-file').click(); }
    $('import').onclick = requestImport;
    $('import-file').onchange = () => importFile($('import-file').files[0]);
    $('download-level').onclick = () => download(false);
    $('download-bank').onclick = () => download(true);
    $('new').onclick = () => { if (confirmReplace()) { command(1); say('Nouveau monde.'); } else focus(); };
    for (const [id, number] of Object.entries({test: 2, pause: 3, restart: 4, previous: 5, next: 6, append: 7, undo: 8, redo: 9, commands: 10}))
        $(id).onclick = () => command(number);
    for (const id of ['world', 'difficulty']) $(id).onchange = () => {
        call('bb_options', null, ['number', 'number'], [Number($('world').value), Number($('difficulty').value)]);
        focus(); update();
    };
    $('builtin').onchange = async () => {
        if ($('builtin').value === '') return;
        const world = Number($('builtin').value);
        const path = '/assets/levels/' + (world === 2 ? 'blaster' : 'Blaster') + '.lv' + world;
        try { await importBytes(Module.FS.readFile(path), 'Blaster.lv' + world, world); }
        catch (error) { say(error.message); }
        $('builtin').value = '';
    };
    Module.canvas.addEventListener('pointerdown', focus);
    Module.canvas.addEventListener('contextmenu', event => event.preventDefault());
    Module.canvas.addEventListener('dragover', event => event.preventDefault());
    Module.canvas.addEventListener('drop', event => {
        event.preventDefault(); event.stopPropagation();
        importFile(event.dataTransfer.files[0]);
    });
    // Keep browser shortcuts available in the HTML forms, but give the original
    // F keys, Ctrl shortcuts and Tab to the C editor when its canvas has focus.
    document.addEventListener('keydown', event => {
        if (!hasCanvasFocus()) return;
        if (/^F(?:[1-9]|1[012])$/.test(event.key) || ['Tab', ' ', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'PageUp', 'PageDown'].includes(event.key) ||
            (event.ctrlKey && ['n', 'o', 's', 'e', 'z', 'y'].includes(event.key.toLowerCase()))) event.preventDefault();
    }, {capture: true});
    window.addEventListener('beforeunload', event => {
        if (Module.editorReady && state(0)) { event.preventDefault(); event.returnValue = ''; }
    });
    function ready() {
        const resize = () => {
            const screen = $('screen');
            const scale = Math.min(screen.clientWidth / 640, screen.clientHeight / 480);
            Module.canvas.style.width = `${640 * scale}px`;
            Module.canvas.style.height = `${480 * scale}px`;
        };
        new ResizeObserver(resize).observe($('screen'));
        resize();
        document.querySelectorAll('#tools button, .toolbar select, #previous, #next, #append, #undo, #redo').forEach(control => { control.disabled = false; });
        say('Prêt. Dessinez, importez un fichier ou testez le niveau avec Tab.');
        focus(); update(); setInterval(update, 200);
        window.dispatchEvent(new Event('brick-editor-ready'));
    }
    return {ready, state, command, getExport, saveBytes, download, importBytes, requestImport, hasCanvasFocus, focus, say};
})();
