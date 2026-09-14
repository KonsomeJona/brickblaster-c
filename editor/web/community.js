/* One public library is shared by the TakoHi editor and the itch.io iframe. */
(() => {
    'use strict';
    const $ = id => document.getElementById(id);
    const api = (window.BRICKBLASTER_COMMUNITY_API || '').replace(/\/$/, '');
    const code = /^\d{13}-[a-f0-9]{16}$/;
    const say = (id, text) => { $(id).textContent = text; };
    let cursor = null, loading = false;
    const shareLink = id => 'https://brickblaster.takohi.me/editor/index.html?level=' + id;
    async function request(path, options = {}) {
        if (!api) throw Error('La bibliothèque publique n’est pas disponible pour cette version.');
        const response = await fetch(api + path, {...options, signal: AbortSignal.timeout(20000)});
        if (!response.ok) {
            let message;
            try { message = (await response.json()).error; } catch {}
            throw Error(message || 'La bibliothèque est indisponible. Réessayez dans un instant.');
        }
        return response;
    }
    async function content(id, metadata = null) {
        if (!code.test(id)) throw Error('Code de niveau invalide.');
        if (!metadata) metadata = await (await request('/levels/' + id + '/metadata')).json();
        const bytes = new Uint8Array(await (await request('/levels/' + id)).arrayBuffer());
        const hash = Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', bytes)), n => n.toString(16).padStart(2, '0')).join('');
        if (bytes.length !== metadata.size || hash !== metadata.sha256) throw Error('Le fichier reçu est incomplet. Réessayez le téléchargement.');
        return {bytes, metadata};
    }
    async function open(id, play = false, metadata = null) {
        const item = await content(id, metadata);
        if (!await BrickEditor.importBytes(item.bytes, item.metadata.filename, item.metadata.world, item.metadata.difficulty)) return;
        if (play) BrickEditor.command(2);
        say('library-status', `« ${item.metadata.title} » ouvert dans ${play ? 'le test' : 'l’éditeur'}.`);
        $('editor-top').scrollIntoView({block: 'start', behavior: 'smooth'});
        BrickEditor.focus();
    }
    function action(text, task) {
        const button = document.createElement('button'); button.textContent = text;
        button.onclick = async () => {
            button.disabled = true;
            try { await task(button); }
            catch (error) { say('library-status', error.message); }
            finally { button.disabled = false; }
        };
        return button;
    }
    function row(level) {
        const tr = document.createElement('tr'); tr.dataset.levelId = level.id;
        for (const value of [level.title, level.author, level.size === 390 ? '1 niveau' : `${level.levels} niveaux`, new Date(level.created).toLocaleDateString('fr')]) {
            const cell = document.createElement('td'); cell.textContent = value; tr.append(cell);
        }
        const cell = document.createElement('td');
        cell.append(action('Éditer', () => open(level.id, false, level)), action('Jouer', () => open(level.id, true, level)),
            action('Télécharger', async () => { const file = await content(level.id, level); BrickEditor.saveBytes(file.bytes, level.filename); }),
            action('Copier lien', async button => {
                const link = shareLink(level.id);
                try { await navigator.clipboard.writeText(link); button.textContent = 'Lien copié'; }
                catch { say('library-status', link); }
            }));
        tr.append(cell); return tr;
    }
    async function refresh(append = false) {
        if (loading) return;
        loading = true; $('library-refresh').disabled = $('library-more').disabled = true;
        say('library-status', 'Chargement des niveaux…');
        try {
            const data = await (await request('/levels' + (append && cursor ? '?cursor=' + encodeURIComponent(cursor) : ''))).json();
            if (!append) $('public-rows').replaceChildren();
            for (const level of data.levels) $('public-rows').append(row(level));
            cursor = data.cursor; $('library-more').hidden = !cursor;
            say('library-status', $('public-rows').children.length ? '' : 'Aucun niveau partagé pour le moment.');
        } catch (error) { say('library-status', error.message); }
        finally { loading = false; $('library-refresh').disabled = $('library-more').disabled = false; }
    }
    $('library-refresh').onclick = () => refresh();
    $('library-more').onclick = () => refresh(true);
    $('code-form').onsubmit = async event => {
        event.preventDefault();
        let value = $('code-input').value.trim();
        try {
            if (!code.test(value)) value = new URL(value).searchParams.get('level') || '';
            await open(value);
        } catch (error) { say('library-status', code.test(value) ? error.message : 'Collez un lien ou un code de niveau partagé.'); }
    };
    function showShare(fromFile = false) {
        $('share-source').value = 'current'; $('share-file').value = ''; $('share-file-label').hidden = true; $('share-file').required = false;
        $('share-name').value = 'Niveau ' + (BrickEditor.state(1) + 1);
        $('share-world').value = String(BrickEditor.state(4)); $('share-difficulty').value = String(BrickEditor.state(5));
        try { $('share-author').value = localStorage.getItem('brickblaster-author') || ''; } catch {}
        if (fromFile) { $('share-source').value='file'; $('share-file-label').hidden=false; $('share-file').required=true; $('share-name').value=''; }
        say('share-status', ''); $('share-dialog').showModal();
    }
    $('share-level').onclick = () => showShare();
    $('share-file-open').onclick = () => showShare(true);
    $('share-source').onchange = () => {
        const fromFile = $('share-source').value === 'file';
        $('share-file-label').hidden = !fromFile; $('share-file').required = fromFile;
    };
    $('share-file').onchange = () => {
        const file = $('share-file').files[0];
        if (file) {
            $('share-name').value = file.name.replace(/\.[^.]+$/, '').slice(0, 100);
            const match = /\.lv([012])$/i.exec(file.name); if (match) $('share-world').value = match[1];
        }
    };
    $('share-cancel').onclick = () => $('share-dialog').close();
    $('share-form').onsubmit = async event => {
        event.preventDefault();
        if ($('share-publish').disabled) return;
        $('share-publish').disabled = true;
        say('share-status', 'Publication…');
        try {
            let file;
            if ($('share-source').value === 'file') {
                const chosen = $('share-file').files[0];
                if (!chosen || ![390, 31200].includes(chosen.size)) throw Error('Choisissez un niveau de 390 octets ou un monde de 31 200 octets.');
                file = {name: chosen.name, bytes: new Uint8Array(await chosen.arrayBuffer())};
            } else file = BrickEditor.getExport(false);
            let binary = ''; for (const byte of file.bytes) binary += String.fromCharCode(byte);
            const payload = {author: $('share-author').value.trim(), title: $('share-name').value.trim(), filename: file.name,
                world: Number($('share-world').value), difficulty: Number($('share-difficulty').value), data: btoa(binary)};
            const result = await (await request('/levels', {method: 'POST', headers: {'content-type': 'application/json'}, body: JSON.stringify(payload)})).json();
            try { localStorage.setItem('brickblaster-author', payload.author); } catch {}
            $('share-dialog').close(); await refresh();
            say('library-status', `« ${result.title} » est public. Lien : ${shareLink(result.id)}`);
        } catch (error) { say('share-status', error.message); }
        finally { $('share-publish').disabled = false; }
    };
    window.addEventListener('brick-editor-ready', async () => {
        $('share-level').disabled = $('share-file-open').disabled = !api;
        const id = new URLSearchParams(location.search).get('level');
        if (id) try { await open(id); } catch (error) { say('library-status', error.message); }
    });
    refresh();
})();
