// tst: pause_settings, the pause menu's Settings: the options in its place and back, the game paused all along
//  - its buttons in order, Settings between resuming and leaving
//  - a closed options menu is the pause menu again, never the main menu
//  - opened again where it is as its scale changes (the UI Scale slider let go, Reset)
//  - resumed with the options open, nothing's left open
//  - run: bash bsh/tst.sh pause_settings
static int zox_tst_ps_stage;

static byte zox_tst_pause_settings_ready(ecs* world) {
    const entity player = dbg_player;
    const entity game = zox_valid(player) ? zox_get_link(world, player, GameLink) : 0;
    zox_tst_progress(zox_tst_ps_stage);
    zox_tst_waiting = "the fixture's player";
    if (!zox_valid(game) || !zox_valid(zox_get_link(world, player, CanvasLink)) || !zox_valid(zox_get_link(world, player, MenuStart))) {
        return 0;
    }
    const entity menu = get_pause_menu(world);
    const entity options = get_pause_options(world);
    static entity opened;
    switch (zox_tst_ps_stage) {
        case 0:
            // paused, as its state's observer does it (no realm here: its state and target both)
            zox_setv(game, GameStateTarget, zox_game_state_paused);
            zox_setv(game, GameState, zox_game_state_paused);
            game_state_pause_menu(world, game, zox_game_state_paused);
            break;
        case 1: {
            zox_tst_waiting = "the pause menu";
            const entity resume = menu ? zox_tst_find_click(world, menu, &button_event_return_to_game) : 0;
            const entity settings = menu ? zox_tst_find_click(world, menu, &button_event_pause_options) : 0;
            const entity leave = menu ? zox_tst_find_click(world, menu, &button_event_end_game) : 0;
            if (!resume || !settings || !leave) {
                return 0;
            }
            // top to bottom, once they're laid out
            if (zox_getv(resume, Position2).y == zox_getv(leave, Position2).y) {
                return 0;
            }
            const float at[3] = { zox_getv(resume, Position2).y, zox_getv(settings, Position2).y, zox_getv(leave, Position2).y };
            zox_tst_check(at[0] > at[1] && at[1] > at[2], "resume, settings, leave are at [%.2f] [%.2f] [%.2f]", at[0], at[1], at[2]);
            zox_tst_click(world, player, settings);
            break;
        }
        case 2:
        case 3:
            zox_tst_waiting = "the options menu";
            if (!options || menu || options == opened) {
                return 0;
            }
            opened = options;
            zox_tst_check(zox_get_parent(world, options) == shared_canvas, "the options aren't on the pause menu's canvas");
            zox_tst_check(zox_getv(game, GameState) == zox_game_state_paused, "its options opened, the game isn't paused");
            if (zox_tst_ps_stage == 2) {
                reopen_menu_options(world, player);
            } else {
                button_event_menu_main(world, (ClickEventData) { .clicker = player });
            }
            break;
        case 4:
            zox_tst_waiting = "the pause menu again";
            if (!menu || options) {
                return 0;
            }
            zox_tst_check(!zox_valid(zox_get_child_by_id(world, player_own_canvas(world, player), zox_id(MenuMain))),
                "the options closed opened the main menu in a game");
            button_event_pause_options(world, (ClickEventData) { .clicker = player });
            break;
        case 5:
            zox_tst_waiting = "the options menu again";
            if (!options) {
                return 0;
            }
            zox_setv(game, GameStateTarget, zox_game_state_playing);
            zox_setv(game, GameState, zox_game_state_playing);
            game_state_pause_menu(world, game, zox_game_state_playing);
            break;
        default:
            zox_tst_waiting = "nothing open, resumed";
            return !menu && !options;
    }
    zox_tst_ps_stage++;
    return 0;
}

static void zox_tst_pause_settings_check(ecs* world) {
    zox_tst_check(!get_pause_menu(world) && !get_pause_options(world), "resumed, a menu is still open");
}
