// tst: realm_style_preview, the new realm window shows its realm's look (sys/colors.c realm_preview_theme_event)
//  - main menu: the header style's fill the game's own theme's
//  - new game: the new realm window's seed (its Seed) makes a theme, the header restyled by it a frame later
//  - Randomise: a new seed, the header restyled again
//  - closed: the main menu, the game's own fill again
//  - run: bash bsh/tst.sh realm_style_preview
int zox_tst_rstyle_stage = 0;
int zox_tst_rstyle_frames = 0;
color zox_tst_rstyle_fills[3];

static inline color zox_tst_rstyle_fill(ecs* world) {
    return style_fill(world, zox_id(Header));
}

byte zox_tst_realm_style_preview_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    zox_tst_rstyle_frames++;
    zox_tst_progress(zox_tst_rstyle_stage * 1000 + zox_tst_rstyle_frames);
    const entity main_menu = zox_tst_menu(world, canvas, zox_id(MenuMain));
    const entity menu = zox_tst_menu(world, canvas, zox_id(MenuNewRealm));
    if (zox_tst_rstyle_stage == 0) {
        zox_tst_waiting = "the main menu";
        if (!zox_tst_main_menu(world, player, canvas)) {
            return 0;
        }
        zox_tst_rstyle_fills[0] = zox_tst_rstyle_fill(world);
        if (!zox_tst_menus_click(world, player, main_menu, &button_event_new_game, "new game")) {
            return 1;
        }
    } else if (zox_tst_rstyle_stage == 1 || zox_tst_rstyle_stage == 2) {
        zox_tst_waiting = "the new realm window restyled";
        if (!menu || zox_tst_rstyle_frames < 10) {
            return 0;
        }
        const color fill = zox_tst_rstyle_fill(world);
        const color before = zox_tst_rstyle_fills[zox_tst_rstyle_stage - 1];
        const entity theme = find_color_theme(world, realm_preview_theme_owner);
        zox_tst_check(theme && zox_getv(theme, Seed) == realm_theme_seed(zox_getv(menu, Seed)),
            "stage [%i]: no theme from the window's seed", zox_tst_rstyle_stage);
        zox_tst_check(!color_equal(fill, before), "stage [%i]: the header's fill didn't change", zox_tst_rstyle_stage);
        zox_tst_rstyle_fills[zox_tst_rstyle_stage] = fill;
        if (zox_tst_rstyle_stage == 1) {
            if (!zox_tst_menus_click(world, player, menu, &on_randomise_new_realm_seed, "randomise")) {
                return 1;
            }
        } else {
            on_cancelled_new_realm(world, (ClickEventData) { .clicker = player });
        }
    } else if (zox_tst_rstyle_stage == 3) {
        zox_tst_waiting = "the main menu again";
        if (!main_menu || zox_tst_rstyle_frames < 10) {
            return 0;
        }
        zox_tst_check(color_equal(zox_tst_rstyle_fill(world), zox_tst_rstyle_fills[0]),
            "back in the main menu, the header's fill isn't the game's own");
        return 1;
    }
    zox_tst_rstyle_stage++;
    zox_tst_rstyle_frames = 0;
    return 0;
}

void zox_tst_realm_style_preview_check(ecs* world) {
    (void) world;
}
