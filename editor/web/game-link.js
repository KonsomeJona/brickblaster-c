/* The full game lives above this editor. Documents never leave the browser
 * when playing locally; public publication remains a separate explicit action. */
window.BrickGameLink = (() => {
    let request = 0;
    const pending = new Map();
    const origin = location.origin;
    window.addEventListener('message', event => {
        if (event.source !== parent || event.origin !== origin) return;
        const data = event.data;
        if (data?.type !== 'brick-game-result' || !pending.has(data.request)) return;
        const callback = pending.get(data.request); pending.delete(data.request);
        clearTimeout(callback.timer);
        if (data.error) callback.reject(Error(data.error)); else callback.resolve();
    });
    function play(bytes, metadata) {
        if (parent === window) {
            throw Error('Ouvrez le jeu avec son éditeur sur brickblaster.takohi.me/play/index.html pour jouer dans le jeu complet.');
        }
        return new Promise((resolve, reject) => {
            const id = ++request;
            const timer = setTimeout(() => { pending.delete(id); reject(Error('Le jeu ne répond pas. Réessayez après son chargement.')); }, 60000);
            pending.set(id, {resolve, reject, timer});
            parent.postMessage({type:'brick-play', request:id, bytes, metadata}, origin);
        });
    }
    async function current(bank) {
        try {
            const file = BrickEditor.getExport(bank);
            await play(file.bytes, {title:bank ? 'Mon monde' : 'Mon niveau '+(BrickEditor.state(1)+1),
                filename:file.name, world:BrickEditor.state(4), difficulty:BrickEditor.state(5)});
            BrickEditor.say((bank ? 'Monde' : 'Niveau')+' chargé dans le jeu au-dessus. Espace lance la balle.');
        } catch (error) { BrickEditor.say(error.message); }
    }
    document.getElementById('play-level').onclick = () => current(false);
    document.getElementById('play-world').onclick = () => current(true);
    function height() {
        if (parent !== window) parent.postMessage({type:'brick-editor-height', height:document.querySelector('main').getBoundingClientRect().height}, origin);
    }
    new ResizeObserver(height).observe(document.querySelector('main'));
    window.addEventListener('brick-editor-ready', height);
    return {play};
})();
