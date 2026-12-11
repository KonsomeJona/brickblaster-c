package me.takohi.brickblaster;

import android.content.Context;
import android.view.KeyEvent;
import com.google.android.libraries.play.games.inputmapping.InputMappingProvider;
import com.google.android.libraries.play.games.inputmapping.datamodel.*;
import java.util.Arrays;
import java.util.Collections;

/** Controls reference for the Play Games overlay. IDs are stable across releases.
 * Alternative keys must be separate actions: a list of keys means a chord.
 * Remapping is disabled because the native game currently uses fixed bindings.
 */
final class PlayGamesInputMap implements InputMappingProvider {
    interface Labels { String apply(int resourceId); }
    private static final int DISABLED = InputEnums.REMAP_OPTION_DISABLED;
    private final InputMap map;

    PlayGamesInputMap(Context context) {
        this(context::getString);
    }

    PlayGamesInputMap(Labels labels) {
        map = InputMap.create(Arrays.asList(
                InputGroup.create(labels.apply(R.string.pc_gameplay), Arrays.asList(
                    key(labels.apply(R.string.pc_left), 0, KeyEvent.KEYCODE_DPAD_LEFT),
                    key(labels.apply(R.string.pc_right), 1, KeyEvent.KEYCODE_DPAD_RIGHT),
                    key(labels.apply(R.string.pc_fire), 2, KeyEvent.KEYCODE_SPACE),
                    key(labels.apply(R.string.pc_pause), 3, KeyEvent.KEYCODE_P),
                    key(labels.apply(R.string.pc_back), 4, KeyEvent.KEYCODE_ESCAPE)), 0, DISABLED),
                InputGroup.create(labels.apply(R.string.pc_menus), Arrays.asList(
                    key(labels.apply(R.string.pc_up), 5, KeyEvent.KEYCODE_DPAD_UP),
                    key(labels.apply(R.string.pc_down), 6, KeyEvent.KEYCODE_DPAD_DOWN),
                    key(labels.apply(R.string.pc_confirm), 7, KeyEvent.KEYCODE_ENTER),
                    key(labels.apply(R.string.pc_erase), 8, KeyEvent.KEYCODE_DEL)), 1, DISABLED),
                InputGroup.create(labels.apply(R.string.pc_player_two), Arrays.asList(
                    key(labels.apply(R.string.pc_p2_left), 9, KeyEvent.KEYCODE_Q),
                    key(labels.apply(R.string.pc_p2_right), 10, KeyEvent.KEYCODE_D),
                    key(labels.apply(R.string.pc_p2_fire), 11, KeyEvent.KEYCODE_F)), 2, DISABLED),
                InputGroup.create(labels.apply(R.string.pc_editor), Arrays.asList(
                    key(labels.apply(R.string.pc_red), 12, KeyEvent.KEYCODE_1),
                    key(labels.apply(R.string.pc_green), 13, KeyEvent.KEYCODE_2),
                    key(labels.apply(R.string.pc_blue), 14, KeyEvent.KEYCODE_3),
                    key(labels.apply(R.string.pc_grey), 15, KeyEvent.KEYCODE_4),
                    key(labels.apply(R.string.pc_normal), 16, KeyEvent.KEYCODE_N),
                    key(labels.apply(R.string.pc_multi), 17, KeyEvent.KEYCODE_M),
                    key(labels.apply(R.string.pc_solid), 18, KeyEvent.KEYCODE_I),
                    key(labels.apply(R.string.pc_transparent), 19, KeyEvent.KEYCODE_T),
                    key(labels.apply(R.string.pc_teleport), 20, KeyEvent.KEYCODE_L),
                    key(labels.apply(R.string.pc_damage_up), 21, KeyEvent.KEYCODE_EQUALS),
                    key(labels.apply(R.string.pc_damage_down), 22, KeyEvent.KEYCODE_MINUS),
                    key(labels.apply(R.string.pc_next_level), 23, KeyEvent.KEYCODE_PAGE_UP),
                    key(labels.apply(R.string.pc_previous_level), 24, KeyEvent.KEYCODE_PAGE_DOWN),
                    key(labels.apply(R.string.pc_save), 25, KeyEvent.KEYCODE_S),
                    key(labels.apply(R.string.pc_load), 26, KeyEvent.KEYCODE_F11),
                    key(labels.apply(R.string.pc_clear), 27, KeyEvent.KEYCODE_F10),
                    InputAction.create(labels.apply(R.string.pc_copy), 28, InputControls.create(Arrays.asList(KeyEvent.KEYCODE_CTRL_LEFT, KeyEvent.KEYCODE_INSERT), Collections.emptyList()), DISABLED)), 3, DISABLED),
                InputGroup.create(labels.apply(R.string.pc_mouse), Arrays.asList(
                    mouse(labels.apply(R.string.pc_move_mouse), 29, InputControls.MOUSE_MOVEMENT),
                    mouse(labels.apply(R.string.pc_click), 30, InputControls.MOUSE_LEFT_CLICK),
                    mouse(labels.apply(R.string.pc_right_click), 31, InputControls.MOUSE_RIGHT_CLICK)), 4, DISABLED)),
                MouseSettings.create(false, false),
                InputIdentifier.create("1.0.0", 0), DISABLED, Collections.emptyList());
    }

    private static InputAction key(String label, long id, int keyCode) {
        return InputAction.create(label, id, InputControls.create(
                Collections.singletonList(keyCode), Collections.emptyList()), DISABLED);
    }

    private static InputAction mouse(String label, long id, int action) {
        return InputAction.create(label, id, InputControls.create(
                Collections.emptyList(), Collections.singletonList(action)), DISABLED);
    }

    @Override
    public InputMap onProvideInputMap() {
        return map;
    }
}
