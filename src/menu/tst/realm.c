// tst: menu_realm, the main menu's realm (menu/eve) from boot to a game and back
//  - at the menu: its walker walks, the camera at its eyes; it's not its game's realm, and none of what it's made of saves
//  - the saves folder's files the same after it (a realm made one more is a game's)
//  - a game started: the realm, its halls, their chunks and the walker gone, the camera follows nothing
//  - the game ended, back at the menu: made again
//  tst: xr_menu_realm, with a headset the camera stays where the menu put it as the walker goes round
//  - run: bash bsh/tst.sh menu_realm (xr_menu_realm)
#define zox_tst_mr_walk_seconds 4
#define zox_tst_mr_camera_lag 0.6f   // it eases after its eyes
static int zox_tst_mr_stage, zox_tst_mr_files, zox_tst_mr_made_count;
static double zox_tst_mr_time;
static entity zox_tst_mr_walker, zox_tst_mr_made[32];
static float3 zox_tst_mr_from, zox_tst_mr_camera_from;
static float zox_tst_mr_furthest, zox_tst_mr_camera_moved;

// every file under a folder
static int zox_tst_mr_count_files(const char* folder) {
    size_t count;
    DirectoryEntry* entries = get_directory_entries(folder, &count);
    int files = 0;
    for (size_t i = 0; i < count; i++) {
        files += entries[i].directory ? 1 + zox_tst_mr_count_files(entries[i].path) : 1;
        free(entries[i].path);
    }
    free(entries);
    return files;
}

static entity zox_tst_mr_realm(ecs* world) {
    return zox_valid(local_game) ? zox_get_child_by_id(world, local_game, zox_id(MainMenuRealm)) : 0;
}

// the realm's walker, 0 till it's there
static entity zox_tst_mr_find_walker(ecs* world) {
    const entity realm = zox_tst_mr_realm(world);
    entity walker = 0;
    if (zox_valid(realm)) {
        zox_each_begin(Npc);
            if (zox_get_link(world, e, RealmLink) == realm) {
                walker = e;
            }
        zox_each_end();
    }
    return walker;
}

void zox_tst_menu_realm_setup() {
    zox_tst_level_setup();
    zoxel_menu_realm = 1;
    zox_disable_vodes = 0;      // its torches
    main_menu_odd_labels = 0;
}

void zox_tst_xr_menu_realm_setup() {
    zox_tst_xr_sim_setup();
    zoxel_menu_realm = 1;
}

// the walker's walk watched for a while: how far it got from where it was, the camera from where it was; 1 once done
static byte zox_tst_mr_watch(ecs* world, entity camera) {
    zox_tst_waiting = "the walker's walk";
    if (!zox_tst_mr_walker) {
        zox_tst_mr_walker = zox_tst_mr_find_walker(world);
        if (!zox_tst_mr_walker) {
            return 0;
        }
        zox_tst_mr_time = zox_current_time;
        zox_tst_mr_from = zox_getv(zox_tst_mr_walker, Position3D);
        zox_tst_mr_camera_from = zox_getv(camera, Position3D);
    }
    zox_tst_mr_furthest = float_max(zox_tst_mr_furthest, float3_distance(zox_tst_mr_from, zox_getv(zox_tst_mr_walker, Position3D)));
    zox_tst_mr_camera_moved = float_max(zox_tst_mr_camera_moved, float3_distance(zox_tst_mr_camera_from, zox_getv(camera, Position3D)));
    zox_tst_progress(zox_tst_mr_stage * 100 + zox_current_time - zox_tst_mr_time);
    return zox_current_time - zox_tst_mr_time > zox_tst_mr_walk_seconds;
}

// what the realm is made of, remembered; none of it a Saver
static void zox_tst_mr_remember(ecs* world) {
    const entity realm = zox_tst_mr_realm(world);
    const entity halls = zox_get_link(world, realm, TerrainLink);
    entity chunks[24];
    const int count = zox_get_children_by_id(world, halls, chunks, 24, zox_id(VoxelNode));
    const int3 size = int3_add(int3_sub(menu_chunks_max, menu_chunks_min), int3_one);
    zox_tst_check(count == size.x * size.y * size.z, "the halls have [%i] chunks", count);
    // a torch's model in the halls for each its shape has, its fire on it
    int torches = 0, burning = 0;
    for (int x = menu_halls_min.x; x <= menu_halls_max.x; x++) for (int y = menu_halls_min.y; y <= menu_halls_max.y; y++) {
        for (int z = menu_halls_min.z; z <= menu_halls_max.z; z++) {
            torches += menu_block_at((int3) { x, y, z }) == menu_torch;
        }
    }
    zox_each_begin(VodeFire);
        const entity block = zox_get_link(world, zox_get_parent(world, e), BlockLink);
        burning += zox_valid(block) && zox_has(block, BlockTorchMounted);
    zox_each_end();
    zox_tst_check(burning == torches, "[%i] torches burn of [%i]", burning, torches);
    zox_tst_mr_made[0] = realm;
    zox_tst_mr_made[1] = halls;
    zox_tst_mr_made[2] = zox_tst_mr_walker;
    zox_tst_mr_made[3] = zox_get_link(world, zox_tst_mr_walker, FollowTarget);
    zox_tst_mr_made[4] = zox_get_link(world, realm, Tilemap);
    zox_tst_mr_made_count = 5;
    for (int i = 0; i < count; i++) {
        zox_tst_mr_made[zox_tst_mr_made_count++] = chunks[i];
    }
    for (int i = 0; i < zox_tst_mr_made_count; i++) {
        zox_tst_check(!zox_has(zox_tst_mr_made[i], Saver), "[%s] is a Saver", zox_getn(zox_tst_mr_made[i]));
    }
    zox_tst_check(!zox_get(realm, FolderPath)->value[0], "the realm has a folder [%s]", zox_get(realm, FolderPath)->value);
    zox_tst_check(!zox_valid(zox_get_link(world, local_game, RealmLink)), "the game has a realm at the menu");
}

byte zox_tst_menu_realm_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    const entity player = zox_players[0];
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    const entity camera = zox_get_link(world, player, CameraLink);
    char saves[max_path_characters];
    get_save_directory(game_name, saves, sizeof(saves));
    switch (zox_tst_mr_stage) {
        case 0:
            if (!zox_tst_mr_walker) {
                zox_tst_mr_files = zox_tst_mr_count_files(saves);
            }
            if (!zox_tst_mr_watch(world, camera)) {
                return 0;
            }
            const entity eyes = zox_get_link(world, camera, FollowTargetLink);
            zox_tst_check(zox_tst_mr_furthest > 1, "its walker got [%.2f] away in [%i]s", zox_tst_mr_furthest, zox_tst_mr_walk_seconds);
            zox_tst_check(zox_valid(eyes) && zox_get_parent(world, eyes) == zox_tst_mr_walker, "the camera doesn't follow its walker");
            const float off = zox_valid(eyes) ? float3_distance(zox_getv(camera, Position3D), zox_getv(eyes, Position3D)) : 99;
            zox_tst_check(off < zox_tst_mr_camera_lag, "the camera's [%.2f] off its walker's eyes", off);
            zox_tst_mr_remember(world);
            break;
        case 1:
            zox_tst_waiting = "the main menu";
            const entity menu = zox_tst_main_menu(world, player, canvas);
            if (!menu) {
                return 0;
            }
            const int files = zox_tst_mr_count_files(saves);
            zox_tst_check(files == zox_tst_mr_files, "[%i] files in the saves, [%i] before the menu's realm", files, zox_tst_mr_files);
            zox_tst_menus_click(world, player, menu, &button_event_new_game, "new game");
            break;
        case 2:
            zox_tst_waiting = "the new realm menu";
            const entity new_realm = zox_tst_menu(world, canvas, zox_id(MenuNewRealm));
            if (!new_realm) {
                return 0;
            }
            zox_tst_menus_click(world, player, new_realm, &on_confirmed_new_realm, "enter realm");
            break;
        case 3:
            zox_tst_waiting = "the game to start playing";
            zox_tst_skip_fade(world, local_game);
            if (zox_tst_game_state(world, player) != zox_game_state_playing) {
                zox_tst_progress(300 + zox_current_time);
                return 0;
            }
            for (int i = 0; i < zox_tst_mr_made_count; i++) {
                zox_tst_check(!zox_valid(zox_tst_mr_made[i]), "the game plays, the menu realm's [%i] [%s] is still there", i,
                    zox_getn(zox_tst_mr_made[i]));
            }
            zox_tst_check(!zox_valid(zox_get_link(world, camera, FollowTargetLink)), "the game's camera still follows something");
            button_event_pause_game(world, (ClickEventData) { .clicker = player });
            break;
        case 4:
            zox_tst_waiting = "the pause menu";
            const entity paused = get_pause_menu(world);
            if (!paused) {
                return 0;
            }
            zox_tst_menus_click(world, player, paused, &button_event_end_game, "end game");
            break;
        default:
            zox_tst_waiting = "the menu's realm again";
            return zox_tst_mr_find_walker(world) != 0;
    }
    zox_tst_mr_stage++;
    return 0;
}

void zox_tst_menu_realm_check(ecs* world) {
    zox_tst_check(zox_tst_mr_stage == 5 && zox_tst_mr_find_walker(world), "it ended at stage [%i]", zox_tst_mr_stage);
}

byte zox_tst_xr_menu_realm_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (!zox_valid(xr_camera)) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    return zox_tst_mr_watch(world, xr_camera);
}

void zox_tst_xr_menu_realm_check(ecs* world) {
    zox_tst_check(zox_tst_mr_furthest > 1, "its walker got [%.2f] away in [%i]s", zox_tst_mr_furthest, zox_tst_mr_walk_seconds);
    zox_tst_check(zox_tst_mr_camera_moved < 0.001f, "the headset's place moved [%.3f] as it walked", zox_tst_mr_camera_moved);
    zox_tst_check(!zox_has(zox_tst_mr_walker, Invisible), "the walker isn't drawn");
    (void) world;
}
