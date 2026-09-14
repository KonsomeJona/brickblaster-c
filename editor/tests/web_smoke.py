"""Real browser files, input, playtest, and optional public-library round trip.

Usage: python3 tests/web_smoke.py URL [--publish]
Live fixtures are recorded in /tmp/brickblaster-qa-ids.json for scoped cleanup.
Requires Playwright/Chromium. Never deletes arbitrary public levels.
"""
import json
import sys
import time
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
URL = sys.argv[1]
PUBLISH = '--publish' in sys.argv
QA = Path('/tmp/brickblaster-qa-ids.json')


def snapshot(page, bank=False):
    return bytes(page.evaluate('(bank)=>Array.from(BrickEditor.getExport(bank).bytes)', bank))


def download(page, action):
    with page.expect_download() as pending:
        action()
    return Path(pending.value.path()).read_bytes()


def ready(page, url):
    page.goto(url, wait_until='domcontentloaded')
    page.wait_for_function('window.Module && Module.editorReady', timeout=60000)
    page.on('dialog', lambda dialog: dialog.accept())
    page.wait_for_timeout(400)


def press(page, key):
    page.locator('#canvas').focus()
    page.keyboard.press(key, delay=100)
    page.wait_for_timeout(150)


with sync_playwright() as p:
    browser = p.chromium.launch(args=['--no-sandbox', '--enable-unsafe-swiftshader'])
    context = browser.new_context(viewport={'width': 1100, 'height': 1000}, accept_downloads=True)
    page = context.new_page()
    errors = []
    page.on('pageerror', lambda error: errors.append(str(error)))
    ready(page, URL)
    original = (ROOT/'assets/levels/Blaster.lv0').read_bytes()
    assert download(page, lambda: page.locator('#download-bank').click()) == original
    for world in (1, 2, 0):
        page.locator('#builtin').select_option(str(world))
        page.wait_for_function('(w)=>BrickEditor.state(4)===w', arg=world)
        name = ('blaster' if world == 2 else 'Blaster') + '.lv' + str(world)
        assert snapshot(page, True) == (ROOT/'assets/levels'/name).read_bytes()
    page.locator('#new').click()
    assert snapshot(page) == bytes(390)
    press(page, 'F1')
    press(page, 'F6')
    # Pointer is mapped from the actual CSS canvas box to original pixels.
    box = page.locator('#canvas').bounding_box()
    page.mouse.click(box['x'] + box['width']*128/640, box['y'] + box['height']*104/480, delay=100)
    page.wait_for_timeout(200)
    edited = snapshot(page)
    assert edited[6*13] == 0x61 and sum(byte != 0 for byte in edited) == 1, [(i,v) for i,v in enumerate(edited) if v]
    assert download(page, lambda: page.locator('#download-level').click()) == edited
    page.locator('#undo').click()
    assert snapshot(page) == bytes(390)
    page.locator('#redo').click()
    assert snapshot(page) == edited
    assert download(page, lambda: press(page, 'F12'))[:390] == edited
    # The native F11 binding must open an actual browser file chooser.
    with page.expect_file_chooser() as chooser:
        press(page, 'F11')
    chooser.value.set_files({'name':'roundtrip.lvl', 'mimeType':'application/octet-stream', 'buffer':edited})
    page.wait_for_timeout(300)
    assert snapshot(page) == edited
    page.locator('#import-file').set_input_files({'name':'broken.lvl','mimeType':'application/octet-stream','buffer':b'bad'})
    page.wait_for_function('document.querySelector("#status").textContent.includes("taille")')
    assert snapshot(page) == edited
    press(page, 'Tab')
    page.wait_for_function('BrickEditor.state(3)===1')
    press(page, 'Space')
    page.wait_for_timeout(500)
    page.locator('#pause').click()
    assert page.evaluate('BrickEditor.state(6)') == 1
    page.screenshot(path='/tmp/brickblaster-web-test.png')
    page.locator('#test').click()
    assert snapshot(page) == edited
    # Resize must preserve the entire 4:3 framebuffer and pointer mapping.
    page.set_viewport_size({'width': 800, 'height': 900})
    page.wait_for_timeout(300)
    size = page.locator('#canvas').evaluate('(e)=>[e.width,e.height,e.clientWidth,e.clientHeight]')
    assert size[:2] == [640,480] and abs(size[2]/size[3]-4/3) < .01, size
    page.set_viewport_size({'width': 1100, 'height': 1000})
    page.wait_for_timeout(300)
    if PUBLISH:
        for from_file in (False, True):
            page.locator('#share-file-open' if from_file else '#share-level').click()
            if from_file:
                page.locator('#share-file').set_input_files({'name':'QA-world.lv1','mimeType':'application/octet-stream','buffer':(ROOT/'assets/levels/Blaster.lv1').read_bytes()})
            page.locator('#share-author').fill('QA automatique')
            title = 'QA temporaire <b>texte</b> ' + str(time.time_ns())
            page.locator('#share-name').fill(title)
            page.locator('#share-name').press('Space')
            assert snapshot(page) == edited, 'HTML typing changed C document'
            with page.expect_response(lambda r: r.request.method=='POST' and r.url.endswith('/levels')) as response:
                page.locator('#share-publish').click()
            result = response.value.json()
            assert response.value.status == 201, result
            ids = json.loads(QA.read_text()) if QA.exists() else []
            ids.append(result['id']); QA.write_text(json.dumps(ids))
            row = page.locator('[data-level-id="'+result['id']+'"]')
            row.wait_for()
            assert row.locator('td').first.inner_text() == title
            expected = (ROOT/'assets/levels/Blaster.lv1').read_bytes() if from_file else edited
            assert download(page, lambda: row.get_by_role('button',name='Télécharger',exact=True).click()) == expected
            other_context = browser.new_context(viewport={'width':1000,'height':900})
            other = other_context.new_page()
            other.on('pageerror', lambda error: errors.append(str(error)))
            ready(other, URL.split('?')[0]+'?level='+result['id'])
            other.wait_for_function('document.querySelector("#library-status").textContent.includes("ouvert")')
            assert snapshot(other, from_file) == expected
            other.locator('[data-level-id="'+result['id']+'"] button').filter(has_text='Jouer').click()
            other.wait_for_function('BrickEditor.state(3)===1')
            other_context.close()
            time.sleep(2.2)  # Respect the deployed POST route's deliberate rate limit.
        # Return to the original bank for the documentation screenshot.
        page.locator('#builtin').select_option('0')
    page.locator('#editor-top').scroll_into_view_if_needed()
    page.wait_for_timeout(500)
    page.screenshot(path='/tmp/brickblaster-web-editor.png')
    assert not errors, errors[:3]
    browser.close()
print('PASS: originals, files, keyboard/mouse, undo/redo, playtest, resize' + (', public publish/list/download/deep-link/play in another browser context' if PUBLISH else ''))
