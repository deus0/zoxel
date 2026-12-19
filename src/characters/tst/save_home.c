// tst: character_home_save, an older realm's player.dat (migrated into its journal on continue) loads its bed
//  respawn point, and the oldest ones without one
//  - player.dat isn't written any more (its journal is: tst player_game_saves), this reads the old formats
//  - one realm folder, no terrain or game flow
//  - run: bash bsh/tst.sh character_home_save
static int zox_tst_chome_stage = 0;
static const float3 zox_tst_chome_position = { 12, 34, 56 };

static byte zox_tst_character_home_save_ready(ecs* world) {
    static entity realm = 0;
    static entity player = 0;
    if (zox_tst_chome_stage == 0) {
        zox_tst_waiting = "the character's home save";
        player = zox_new();
        realm = zox_new();
        char* folder = join_paths(zox_tst_dir(), "character_home_save");
        create_new_directory(folder);
        char* file = join_path(folder, "player.dat");
        remove(file);
        free(file);
        set_FolderPath(world, realm, folder);
        free(folder);
        zox_tst_chome_stage = 1;
        return 0;
    }
    const FolderPath* path = zox_get(realm, FolderPath);
    if (zox_tst_chome_stage == 1) {
        const SaveDataCharacter save = { .position = zox_tst_chome_position, .has_home = 1,
            .home = zox_tst_chome_position };
        zox_tst_check(save_file_struct(path->value, "player.dat", &save, sizeof(save)), "could not write the fixture");
        zox_remove(player, HomePosition);
        float3 position, euler;
        float4 rotation;
        load_character_player(world, realm, player, &position, &euler, &rotation);
        zox_tst_check(zox_has(player, HomePosition) && float3_equals(zox_getv(player, HomePosition), zox_tst_chome_position),
            "loading didn't restore the bed respawn point");
        zox_tst_check(float3_equals(position, zox_tst_chome_position), "loading changed the character's saved position");
        const SaveDataCharacterLegacy legacy = { .position = { 1, 2, 3 }, .euler = float3_zero };
        zox_tst_check(save_file_struct(path->value, "player.dat", &legacy, sizeof(legacy)), "could not write the legacy fixture");
        load_character_player(world, realm, player, &position, &euler, &rotation);
        zox_tst_check(float3_equals(position, legacy.position) && !zox_has(player, HomePosition),
            "a legacy save didn't load or left a stale respawn point");
        zox_delete(player);
        zox_delete(realm);
        return 1;
    }
    return 1;
}

static void zox_tst_character_home_save_check(ecs* world) {
    (void) world;
}
