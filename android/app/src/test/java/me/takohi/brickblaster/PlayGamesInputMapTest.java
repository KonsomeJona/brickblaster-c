package me.takohi.brickblaster;

import android.view.KeyEvent;
import com.google.android.libraries.play.games.inputmapping.datamodel.*;
import org.junit.Test;
import java.util.HashSet;
import java.util.Set;
import static org.junit.Assert.*;

public class PlayGamesInputMapTest {
    @Test public void overlayHasUniqueIdsAndReportsWorkingPcControls() {
        InputMap map = new PlayGamesInputMap(id -> "label " + id).onProvideInputMap();
        Set<Long> groups = new HashSet<>(), actions = new HashSet<>();
        Set<Integer> keys = new HashSet<>(), mouse = new HashSet<>();
        assertEquals(InputEnums.REMAP_OPTION_DISABLED, map.inputRemappingOption());
        assertTrue(map.reservedControls().isEmpty());
        for (InputGroup group : map.inputGroups()) {
            assertTrue(groups.add(group.inputGroupId().uniqueId()));
            for (InputAction action : group.inputActions()) {
                assertTrue(actions.add(action.inputActionId().uniqueId()));
                assertFalse(action.actionLabel().isEmpty());
                assertEquals(InputEnums.REMAP_OPTION_DISABLED, action.inputRemappingOption());
                InputControls controls = action.inputControls();
                // Multi-key controls mean simultaneous presses, not aliases.
                if (controls.keycodes().size() > 1) {
                    assertEquals(2, controls.keycodes().size());
                    assertTrue(controls.keycodes().contains(KeyEvent.KEYCODE_CTRL_LEFT));
                    assertTrue(controls.keycodes().contains(KeyEvent.KEYCODE_INSERT));
                }
                keys.addAll(controls.keycodes());
                mouse.addAll(controls.mouseActions());
            }
        }
        for (int key : new int[]{KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT,
                KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_SPACE,
                KeyEvent.KEYCODE_P, KeyEvent.KEYCODE_ESCAPE, KeyEvent.KEYCODE_ENTER,
                KeyEvent.KEYCODE_DEL, KeyEvent.KEYCODE_Q, KeyEvent.KEYCODE_D, KeyEvent.KEYCODE_F,
                KeyEvent.KEYCODE_S, KeyEvent.KEYCODE_F10, KeyEvent.KEYCODE_F11})
            assertTrue("Missing key " + key, keys.contains(key));
        assertTrue(mouse.contains(InputControls.MOUSE_MOVEMENT));
        assertTrue(mouse.contains(InputControls.MOUSE_LEFT_CLICK));
        assertTrue(mouse.contains(InputControls.MOUSE_RIGHT_CLICK));
    }
}
