// tst: render_distance, Far RD and Near RD changed under a streamer that stands still (streaming/sys/settings.c)
//  - far 4: a column 4 away; set to 2 it goes, back to 4 it's there again
//  - near 1 to 4: that column takes its nearer lod
//  - run: bash bsh/tst.sh render_distance
static byte zox_tst_rd_stage;

static void zox_tst_rd_set(ecs* world, entity tag, byte value) {
    const entity setting = zox_get_child_by_id(world, main_app, tag);
    zox_tst_check(zox_valid(setting), "a render distance setting is missing");
    if (zox_valid(setting)) {
        zox_setv(setting, SettingByte, value);
        zox_add(setting, Dirty);
    }
}

static byte zox_tst_render_distance_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    zox_tst_progress(zox_tst_rd_stage);
    const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, (int2) { 4, 0 });
    const byte there = zox_valid(tunk) && !zox_has(tunk, TunkUnloading);
    switch (zox_tst_rd_stage) {
        case 0: {
            terrain_lod_near = 1;
            terrain_lod_far = 4;
            const entity streamer = spawn_streamer(world, prefab_streamer, terrain, float3_zero);
            zox_setv(streamer, StreamerLevel, stream_level_tunk);
            streamer_restream(world, streamer);
            break;
        }
        case 1:
            zox_tst_waiting = "the column at its far distance";
            if (!there) {
                return 0;
            }
            zox_tst_rd_set(world, zox_id(SettingFarRD), 2);
            break;
        case 2:
            zox_tst_waiting = "that column gone, Far RD nearer";
            if (there) {
                return 0;
            }
            zox_tst_rd_set(world, zox_id(SettingFarRD), 4);
            break;
        case 3:
            zox_tst_waiting = "it back, Far RD as it was";
            if (!there || !zox_has(tunk, Chunk3Stack)) {
                return 0;
            }
            zox_tst_check(zox_getv(tunk, SimulationLod) > 0, "the column's at full detail already");
            zox_tst_rd_set(world, zox_id(SettingNearRD), 4);
            break;
        default:
            zox_tst_waiting = "its nearer lod, Near RD farther";
            return there && zox_getv(tunk, SimulationLod) == camera_distance_to_simulation_lod(4) && !zox_getv(tunk, SimulationLod);
    }
    zox_tst_rd_stage++;
    return 0;
}
