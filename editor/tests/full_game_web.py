"""Full page: real game campaign loading, editor isolation, and public world selection.

Usage: python3 full_game_web.py URL [--publish]
--publish creates two QA fixtures, recorded for scripts/cleanup_qa.py.
"""
from pathlib import Path
import json
import sys
import time
from playwright.sync_api import sync_playwright

url=sys.argv[1]
publish='--publish' in sys.argv
ledger=Path('/tmp/brickblaster-qa-ids.json')
world=bytearray(b'\xff'*31200)
world[:780]=bytes(780)
world[390+78]=0x61
single=bytes(world[390:780])


def frames(page):
    game=next(f for f in page.frames if '/game/index.html' in f.url)
    editor=next(f for f in page.frames if '/editor/index.html' in f.url)
    game.wait_for_function('window.Module && Module.gameReady',timeout=90000)
    editor.wait_for_function('window.Module && Module.editorReady',timeout=90000)
    return game,editor


def doc(editor):
    return bytes(editor.evaluate('Array.from(BrickEditor.getExport(true).bytes)'))


with sync_playwright() as p:
    browser=p.chromium.launch(args=['--no-sandbox','--enable-unsafe-swiftshader'])
    page=browser.new_page(viewport={'width':1100,'height':1000},accept_downloads=True)
    errors=[]
    page.on('pageerror',lambda error:errors.append(str(error)))
    page.on('dialog',lambda dialog:dialog.accept())
    page.goto(url,wait_until='domcontentloaded')
    page.wait_for_function('document.querySelector("#editor").contentWindow.Module?.editorReady',timeout=90000)
    game,editor=frames(page)
    assert page.locator('#editor').bounding_box()['y'] > page.locator('#game').bounding_box()['y']
    editor.locator('#import-file').set_input_files({'name':'QA-world.lv1','mimeType':'application/octet-stream','buffer':bytes(world)})
    editor.wait_for_function('BrickEditor.state(2)===2')
    before=doc(editor)
    editor.locator('#play-world').click()
    game.wait_for_function('BrickGame.state(3)===1 && BrickGame.state(2)===2 && BrickGame.state(1)===1')
    assert editor.evaluate('BrickEditor.state(3)')==0, 'Started the editor preview instead of the real game'
    game.locator('#canvas').press('Space',delay=100)
    game.wait_for_function('BrickGame.state(1)===2',timeout=30000)
    assert game.evaluate('Module.ccall("bb_game_cell","number",["number"],[78])')==0x61
    assert doc(editor)==before
    page.locator('#original').click()
    game.wait_for_function('BrickGame.state(3)===0 && BrickGame.state(2)===40')
    # A standalone empty level finishes after one board; never loads original level 2.
    editor.locator('#play-level').click()
    game.wait_for_function('BrickGame.state(3)===1 && BrickGame.state(2)===1')
    game.locator('#canvas').press('Space',delay=100)
    game.wait_for_function('BrickGame.state(0)===11',timeout=30000)
    assert doc(editor)==before
    if publish:
        for bank in (True,False):
            if bank:
                editor.locator('#share-world-open').click()
                assert editor.locator('#share-source').input_value()=='bank'
            else:
                editor.locator('#share-file-open').click()
                editor.locator('#share-file').set_input_files({'name':'QA-single.lvl','mimeType':'application/octet-stream','buffer':single})
            editor.locator('#share-author').fill('QA automatique')
            editor.locator('#share-name').fill('QA temporaire jeu '+str(time.time_ns()))
            with page.expect_response(lambda r:r.request.method=='POST' and r.url.endswith('/levels')) as response:
                editor.locator('#share-publish').click()
            metadata=response.value.json();assert response.value.status==201,metadata
            ids=json.loads(ledger.read_text()) if ledger.exists() else []
            ids.append(metadata['id']);ledger.write_text(json.dumps(ids))
            row=editor.locator('[data-level-id="'+metadata['id']+'"]');row.wait_for()
            if bank:
                row.locator('select').select_option('2')
                game.wait_for_function('BrickGame.state(2)===1 && BrickGame.state(0)===2')
                assert game.evaluate('Module.ccall("bb_game_cell","number",["number"],[78])')==0x61
            row.get_by_role('button',name='Jouer le monde' if bank else 'Jouer le niveau',exact=True).click()
            game.wait_for_function('(n)=>BrickGame.state(2)===n && BrickGame.state(0)===2',arg=2 if bank else 1)
            assert doc(editor)==before
            with page.expect_download() as download:row.get_by_role('button',name='Télécharger',exact=True).click()
            assert Path(download.value.path()).read_bytes()==(bytes(world) if bank else single)
            other=browser.new_page()
            other.goto(url.split('?')[0]+'?level='+metadata['id'],wait_until='domcontentloaded')
            other.wait_for_function('document.querySelector("#game").contentWindow.BrickGame?.state(3)===1',timeout=90000)
            other_game,other_editor=frames(other)
            assert other_game.evaluate('BrickGame.state(2)')==(2 if bank else 1)
            assert other_editor.evaluate('BrickEditor.state(3)')==0
            other.close()
    editor.locator('#canvas').press('Space',delay=100)
    editor.wait_for_function('BrickEditor.state(0)===1')
    edited=doc(editor)
    editor.locator('#play-world').click()
    game.wait_for_function('BrickGame.state(3)===1')
    assert editor.evaluate('BrickEditor.state(0)')==1, 'Playing marked an unsaved drawing as saved'
    assert doc(editor)==edited
    page.locator('#original').click()
    page.screenshot(path='/tmp/brickblaster-stacked-page.png',full_page=True)
    assert not errors,errors[:3]
    browser.close()
print('PASS: game above editor, world loads and advances in real game, level ends, originals restore, editor unchanged'+(', public level/world play/download/select/deep links' if publish else ''))
