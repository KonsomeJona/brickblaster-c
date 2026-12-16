"""Linux UI integration: xvfb-run -a python3 tests/gui_smoke.py /path/to/exe.
Requires xdotool. Files are created only in an isolated temporary directory.
"""
import pathlib
import subprocess
import sys
import tempfile
import time


def run(*args):
    return subprocess.check_output(args, text=True).strip()


with tempfile.TemporaryDirectory(prefix="blaster-editor-gui-") as tmp:
    folder = pathlib.Path(tmp)
    with (folder / "app.log").open("w") as log:
        app = subprocess.Popen([str(pathlib.Path(sys.argv[1]).resolve())], stdout=log, stderr=log)
        try:
            window = ""
            for _ in range(100):
                found = subprocess.run(["xdotool", "search", "--onlyvisible", "--name", "BrickBlaster - Editeur original"],
                                       capture_output=True, text=True)
                if found.returncode == 0:
                    window = found.stdout.splitlines()[0]
                    break
                assert app.poll() is None, "Application stopped during startup"
                time.sleep(0.1)
            assert window, "Window not found"
            # Audio-device discovery can be slow on virtual desktops.
            for _ in range(900):
                assert app.poll() is None, "Application stopped while loading"
                if "EDITOR_READY" in (folder / "app.log").read_text():
                    break
                time.sleep(0.1)
            else:
                raise AssertionError("Editor did not finish loading")
            run("xdotool", "windowfocus", window)
            # Let the first GPU frame finish before injecting a short click.
            time.sleep(1.5)

            def key(name):
                keys = name.split("+")
                for part in keys:
                    run("xdotool", "keydown", part)
                time.sleep(0.2)
                for part in reversed(keys):
                    run("xdotool", "keyup", part)
                time.sleep(0.15)

            def path_dialog(shortcut, target):
                key(shortcut)
                run("xdotool", "type", "--clearmodifiers", "--delay", "20", str(target))
                key("Return")

            # Place one normal green brick at row 7, col 0.
            run("xdotool", "mousemove", "--window", window, "248", "240")
            run("xdotool", "mousedown", "1")
            time.sleep(0.3)
            run("xdotool", "mouseup", "1")
            time.sleep(0.2)
            # Original panel F8 selects orange; F9 selects the teleporter.
            key("F8")
            key("F9")
            run("xdotool", "mousemove", "--window", window, "312", "240")
            run("xdotool", "mousedown", "1")
            time.sleep(0.3)
            run("xdotool", "mouseup", "1")
            # Added commands are a temporary Escape overlay, not the main screen.
            key("Escape")
            key("Escape")
            # Holding Down must repeat and stop at the original Y=400.
            run("xdotool", "keydown", "Down")
            time.sleep(2.6)
            run("xdotool", "keyup", "Down")
            key("space")
            bank = folder / "world.lv0"
            path_dialog("F12", bank)
            raw = bank.read_bytes()
            assert len(raw) == 31200
            assert raw[7 * 13] == 0x21, [(i,b) for i,b in enumerate(raw[:390]) if b]
            assert raw[:390].count(0x21) == 1
            assert raw[7 * 13 + 1] == 0xd8
            assert raw[25 * 13 + 1] == 0xd8
            assert raw[26 * 13:390] == bytes(4 * 13)
            assert raw[390:] == b"\xff" * (31200 - 390)
            single = folder / "single.lvl"
            path_dialog("ctrl+e", single)
            assert single.read_bytes() == raw[:390]

            # Test then return, and verify the exported level is identical.
            key("Tab")
            key("space")
            time.sleep(0.5)
            key("Tab")
            after = folder / "after.lv0"
            path_dialog("ctrl+s", after)
            assert after.read_bytes() == raw

            # New document, import original export, export again.
            key("ctrl+n")
            path_dialog("F11", bank)
            again = folder / "again.lv0"
            path_dialog("ctrl+s", again)
            assert again.read_bytes() == raw
            # Resize and click left of the grid; no brick may be added.
            run("xdotool", "windowsize", window, "896", "672")
            time.sleep(0.3)
            run("xdotool", "mousemove", "--window", window, "154", "200")
            run("xdotool", "mousedown", "1")
            time.sleep(0.3)
            run("xdotool", "mouseup", "1")
            untouched = folder / "untouched.lv0"
            path_dialog("ctrl+s", untouched)
            assert untouched.read_bytes() == raw
            # Restore a fresh canvas and probe the original simultaneous-input
            # priorities. Keep both buttons held until Space has been read.
            key("ctrl+n")
            run("xdotool", "windowsize", window, "1280", "960")
            time.sleep(0.3)
            run("xdotool", "mousemove", "--window", window, "248", "240")
            key("F1")
            key("F5")
            run("xdotool", "keydown", "space")
            time.sleep(0.3)
            run("xdotool", "keydown", "Delete", "Right", "F9")
            run("xdotool", "mousedown", "2", "mousedown", "3", "mousedown", "1")
            time.sleep(0.2)
            run("xdotool", "keyup", "Delete", "Right", "F9", "space")
            run("xdotool", "mouseup", "1", "mouseup", "2", "mouseup", "3")
            time.sleep(0.2)
            # The cursor must still be on the same cell, with its old brush.
            key("space")
            priority = folder / "priority.lv0"
            path_dialog("ctrl+s", priority)
            data=priority.read_bytes()
            assert data[7*13]==0x21
            assert sum(bool(b) for b in data[:390])==1
            # Right alone erases; middle alone paints (read_click BL != 2).
            run("xdotool", "mousedown", "3")
            time.sleep(0.12)
            run("xdotool", "mouseup", "3")
            erased=folder / "erased.lv0"
            path_dialog("ctrl+s", erased)
            assert erased.read_bytes()[:390]==bytes(390)
            run("xdotool", "mousedown", "2")
            time.sleep(0.12)
            run("xdotool", "mouseup", "2")
            middle=folder / "middle.lv0"
            path_dialog("ctrl+s", middle)
            assert middle.read_bytes()==data
            # Both buttons held: draw must win over right-button erase.
            run("xdotool", "mousedown", "1", "mousedown", "3")
            time.sleep(0.15)
            run("xdotool", "mouseup", "3", "mouseup", "1")
            both=folder / "both.lv0"
            path_dialog("ctrl+s", both)
            assert both.read_bytes()==data
            print("PASS: original keys, bounds, simultaneous inputs, right erase/middle and both buttons draw, exports, play/return, import, resize.")
        except BaseException:
            subprocess.run(["import", "-window", window, "/tmp/brickblaster-editor-gui-failure.png"])
            print((folder / "app.log").read_text()[-2500:])
            raise
        finally:
            app.terminate()
            try:
                app.wait(timeout=5)
            except subprocess.TimeoutExpired:
                app.kill()
                app.wait()
