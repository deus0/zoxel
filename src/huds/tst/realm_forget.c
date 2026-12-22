// tst: realm_forget, the realm menu's Forget asks first (a confirm menu, spawn_menu_realm_forget)
//  - Forget opens the confirm menu, the save folder still there; Keep goes back to the realm menu, folder still there
//  - Forget then the confirm's Forget deletes it, the folder gone
//  - run: bash bsh/tst.sh realm_forget
int zox_tst_realm_forget_stage = 0;
int zox_tst_realm_forget_frames = 0;
static char zox_tst_realm_forget_folder[520] = { 0 };

byte zox_tst_realm_forget_ready(ecs* world) {
    const entity player = dbg_player;
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    zox_tst_realm_forget_frames++;
    zox_tst_progress(zox_tst_realm_forget_stage);
    if (zox_tst_realm_forget_stage == 0) {
        // the main menu up (the start menu pressed, like a player)
        zox_tst_waiting = "a player with a canvas, its main menu";
        if (!zox_valid(canvas) || !zox_tst_main_menu(world, player, canvas)) {
            return 0;
        }
        char saves[512];
        get_save_directory(game_name, saves, sizeof(saves));
        zox_tst_check(zox_mkdirs(saves), "couldn't make [%s]", saves);
        // a saved realm to forget
        const long now = (long) time(NULL);
        zox_tst_realm_info_make(saves, "forget", (RealmInfo) { .seed = 44, .name = "Doomed", .played = 60, .last = now, .time = 1234.5 });
        snprintf(zox_tst_realm_forget_folder, sizeof(zox_tst_realm_forget_folder), "%s/forget", saves);
        zox_tst_check(has_path_directory(zox_tst_realm_forget_folder), "the realm folder [%s] wasn't made", zox_tst_realm_forget_folder);
        // load it, as button_event_load_confirm does, the realm menu up as its delay does
        const entity game = zox_get_link(world, player, GameLink);
        load_save_realm(world, game, zox_tst_realm_forget_folder);
        spawn_menu_realm(world, player);
        zox_tst_realm_forget_stage = 1;
        zox_tst_realm_forget_frames = 0;
        return 0;
    }
    // a few frames between the events, the menus swapping
    if (zox_tst_realm_forget_frames < 2) {
        zox_tst_waiting = "frames between the menu events";
        return 0;
    }
    const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuRealm));
    switch (zox_tst_realm_forget_stage) {
    case 1:
        // Forget asks first: the realm menu goes, a MenuRealm (the confirm) is up, the folder stays
        zox_tst_check(zox_valid(menu), "no realm menu");
        button_event_menu_realm_forget(world, (ClickEventData) { .clicker = player });
        zox_tst_realm_forget_stage = 2;
        zox_tst_realm_forget_frames = 0;
        return 0;
    case 2:
        // the confirm is up, the folder still there; Keep goes back to the realm menu
        zox_tst_check(zox_valid(menu), "no confirm menu after Forget");
        zox_tst_check(has_path_directory(zox_tst_realm_forget_folder), "Forget deleted [%s]", zox_tst_realm_forget_folder);
        button_event_menu_realm_keep(world, (ClickEventData) { .clicker = player });
        zox_tst_realm_forget_stage = 3;
        zox_tst_realm_forget_frames = 0;
        return 0;
    case 3:
        // back to the realm menu, folder still there; Forget asks again, then its Forget deletes
        zox_tst_check(zox_valid(menu), "no realm menu after Keep");
        zox_tst_check(has_path_directory(zox_tst_realm_forget_folder), "Keep deleted [%s]", zox_tst_realm_forget_folder);
        button_event_menu_realm_forget(world, (ClickEventData) { .clicker = player });
        zox_tst_realm_forget_stage = 4;
        zox_tst_realm_forget_frames = 0;
        return 0;
    case 4:
        // the confirm's Forget deletes the realm and its folder
        button_event_menu_realm_delete(world, (ClickEventData) { .clicker = player });
        zox_tst_realm_forget_stage = 5;
        zox_tst_realm_forget_frames = 0;
        return 0;
    default:
        zox_tst_check(!has_path_directory(zox_tst_realm_forget_folder), "the forgotten realm's folder [%s] is still there", zox_tst_realm_forget_folder);
        return 1;
    }
}

void zox_tst_realm_forget_check(ecs* world) {
    (void) world;
}
