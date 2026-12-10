// tst: keyboard_events, key zevices emit one press and release, then clear their event tags
static entity zox_tst_keyboard;
static entity zox_tst_keyboard_key;
static byte zox_tst_keyboard_step;
static uint zox_tst_keyboard_downs;
static uint zox_tst_keyboard_ups;

void zox_tst_keyboard_down_event(iter* it) {
    for (int i = 0; i < it->count; i++) {
        if (it->entities[i] == zox_tst_keyboard_key) {
            zox_tst_keyboard_downs++;
        }
    }
}

void zox_tst_keyboard_up_event(iter* it) {
    for (int i = 0; i < it->count; i++) {
        if (it->entities[i] == zox_tst_keyboard_key) {
            zox_tst_keyboard_ups++;
        }
    }
}

byte zox_tst_keyboard_events_ready(ecs* world) {
    switch (zox_tst_keyboard_step) {
        case 0:
            zox_tst_keyboard = spawn_keyboard(world, prefab_keyboard);
            zox_tst_keyboard_key = keyboard_get_key(world, zox_tst_keyboard, zox_key_w);
            zox_tst_check(zox_tst_keyboard_key != 0, "the keyboard has no W key zevice");
            zox_tst_check(zox_get_children_count(world, zox_tst_keyboard) == zox_key_count - 1,
                "the keyboard has [%i] keys, expected [%i]", zox_get_children_count(world, zox_tst_keyboard), zox_key_count - 1);
            zox_defer_begin();
            keyboard_set_key(world, zox_tst_keyboard_key, 1);
            zox_tst_check(keyboard_key_pressed(world, zox_tst_keyboard, zox_key_w),
                "a later input system cannot see this frame's press before commands merge");
            zox_defer_end();
            break;
        case 1:
            zox_tst_check(zox_tst_keyboard_downs == 1, "one press emitted [%u] KeyDown events", zox_tst_keyboard_downs);
            zox_tst_check(keyboard_key_down(world, zox_tst_keyboard, zox_key_w), "the W key is not held");
            zox_tst_check(!zox_has(zox_tst_keyboard_key, KeyDown), "KeyDown survived the input reset");
            keyboard_set_key(world, zox_tst_keyboard_key, 1);
            break;
        case 2:
            zox_tst_check(zox_tst_keyboard_downs == 1, "a held key repeated KeyDown");
            keyboard_set_key(world, zox_tst_keyboard_key, 0);
            break;
        case 3:
            zox_tst_check(zox_tst_keyboard_ups == 1, "one release emitted [%u] KeyUp events", zox_tst_keyboard_ups);
            zox_tst_check(!keyboard_key_down(world, zox_tst_keyboard, zox_key_w), "the W key stayed held");
            zox_tst_check(!zox_has(zox_tst_keyboard_key, KeyUp), "KeyUp survived the input reset");
            keyboard_set_key(world, zox_tst_keyboard_key, 0);
            break;
        default:
            zox_tst_check(zox_tst_keyboard_ups == 1, "a released key repeated KeyUp");
            return 1;
    }
    zox_tst_keyboard_step++;
    return 0;
}

void zox_tst_keyboard_events_check(ecs* world) {
    (void) world;
}
