// tst: character_home_save, a player's bed respawn point saves and loads, including legacy saves without one
//  - one saver character and realm folder, no terrain or game flow
//  - run: bash bsh/tst.sh character_home_save
static int zox_tst_chome_stage = 0;
static entity zox_tst_chome_character = 0;
static const float3 zox_tst_chome_position = { 12, 34, 56 };

static byte zox_tst_character_home_save_ready(ecs* world) {
    static entity realm = 0;
    if (zox_tst_chome_stage == 0) {
        zox_tst_waiting = "the character's home save";
        if (!zox_valid(dbg_player)) {
            return 0;
        }
        realm = zox_new();
        char* folder = join_paths(zox_tst_dir(), "character_home_save");
        create_new_directory(folder);
        char* file = join_path(folder, "player.dat");
        remove(file);
        free(file);
        set_FolderPath(world, realm, folder);
        free(folder);
        zox_tst_chome_character = zox_new();
        zox_add(zox_tst_chome_character, Saver);
        zox_setv(zox_tst_chome_character, Position3D, zox_tst_chome_position);
        zox_setv(zox_tst_chome_character, Rotation3D, quaternion_identity);
        zox_setv(zox_tst_chome_character, SaveHash, 0);
        zox_set_link(world, zox_tst_chome_character, RealmLink, realm);
        zox_set_link(world, zox_tst_chome_character, PlayerLink, dbg_player);
        zox_setv(dbg_player, HomePosition, zox_tst_chome_position);
        zox_tst_chome_stage = 1;
        return 0;
    }
    const FolderPath* path = zox_get(realm, FolderPath);
    if (zox_tst_chome_stage == 1) {
        zox_tst_waiting = "the character save to reach disk";
        if (!has_save_game_file(path->value, "player.dat")) {
            return 0;
        }
        SaveDataCharacter save = { 0 };
        zox_tst_check(load_file_struct(path->value, "player.dat", &save, sizeof(save)) && save.has_home &&
            float3_equals(save.home, zox_tst_chome_position), "the save has no bed respawn point");
        zox_remove(dbg_player, HomePosition);
        float3 position, euler;
        float4 rotation;
        load_character_player(world, realm, dbg_player, &position, &euler, &rotation);
        zox_tst_check(zox_has(dbg_player, HomePosition) && float3_equals(zox_getv(dbg_player, HomePosition), zox_tst_chome_position),
            "loading didn't restore the bed respawn point");
        zox_tst_check(float3_equals(position, zox_tst_chome_position), "loading changed the character's saved position");
        const SaveDataCharacterLegacy legacy = { .position = { 1, 2, 3 }, .euler = float3_zero };
        zox_tst_check(save_file_struct(path->value, "player.dat", &legacy, sizeof(legacy)), "could not write the legacy fixture");
        load_character_player(world, realm, dbg_player, &position, &euler, &rotation);
        zox_tst_check(float3_equals(position, legacy.position) && !zox_has(dbg_player, HomePosition),
            "a legacy save didn't load or left a stale respawn point");
        zox_delete(zox_tst_chome_character);
        zox_delete(realm);
        return 1;
    }
    return 1;
}

static void zox_tst_character_home_save_check(ecs* world) {
    (void) world;
}
