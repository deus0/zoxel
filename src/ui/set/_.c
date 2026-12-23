float ui_scale = 1;
byte keyboard_navigation_mode = 0;
#include "animations.c"
#include "buttons.c"
#include "icons.c"
#include "input.c"
#include "selection.c"
#include "windows.c"

// the biggest scale a window's uis fit it at: its tighter side over the pixels they're laid out in at scale 1
//  (a 16:9 screen's is its height's, a phone's held upright its width's)
#define ui_scale_side 272
float calculate_ui_scale(int2 size) {
    return float_max(0.25f, float_min(4, int_min(size.x, size.y) / (float) ui_scale_side));
}

void key_down_toggle_keyboard_navigation(
    ecs *world,
    int32_t keycode)
{
    if (keycode == zox_key_TAB) {
        keyboard_navigation_mode = !keyboard_navigation_mode;
        zox_log("Toggled Navigation [%s]", keyboard_navigation_mode ? "On" : "Off");
    }
}
