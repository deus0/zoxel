// Captures the nearest cave mouth to the player from outside, then its tunnel from inside, glow stones set in its walls
//  - cave_mouth.png: from in front of it, looking down into it; cave_tunnel.png: standing in it past its slope
static byte zox_tst_cavev_stage = 0;
static CaveSegments zox_tst_cavev_worm;

// the worm of the nearest mouth, 0 if the regions round the player have none
static byte zox_tst_cavev_find(ecs* world, entity terrain, float3 position) {
    float best = FLT_MAX;
    entity regions[zox_children_capacity];
    const uint regions_count = zox_get_children_by_id(world, terrain, regions, zox_children_capacity, zox_id(Region));
    for (uint r = 0; r < regions_count; r++) {
        entity mouths[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, regions[r], mouths, zox_children_capacity, zox_id(CaveMouth));
        for (uint m = 0; m < count; m++) {
            const CaveSegments* segments = zox_get(mouths[m], CaveSegments);
            const float distance = float3_distance(segments->value[0].start, position);
            if (distance < best) {
                best = distance;
                clone_CaveSegments(&zox_tst_cavev_worm, segments);
            }
        }
    }
    return best < FLT_MAX;
}

// the player's feet at a place in blocks, looking along a way
static void zox_tst_cavev_stand(ecs* world, entity character, float3 at, float3 way, float block, float pitch) {
    zox_setv(character, Position3D, float3_scale(at, block));
    zox_setv(character, Velocity3D, float3_zero);
    zox_tst_dview_face(world, character, (int) roundf(way.x * 100), (int) roundf(way.z * 100));
    zox_tst_head_camera_pitch(world, get_skeleton(world, character), pitch);
    zox_tst_cavev_stage++;
    zox_tst_dview_calm = 0;
    zox_tst_dview_time = zox_current_time;
}

byte zox_tst_cave_view_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float block = zox_getv(terrain, BlockScale);
    zox_tst_waiting = "the terrain settled round the player";
    if (!zox_tst_dview_settled(world, terrain) || zox_screenshot_request[0]) {
        return 0;
    }
    const CaveSegment* worm = zox_tst_cavev_worm.value;
    if (zox_tst_cavev_stage == 0) {
        if (!zox_tst_cavev_find(world, terrain, float3_scale(zox_getv(character, Position3D), 1 / block))) {
            zox_tst_check(0, "no mouth in the player's regions");
            return 1;
        }
        worm = zox_tst_cavev_worm.value;
        const float3 way = float3_normalize(float3_sub(worm[1].end, worm[0].start));
        TerrainHeights th;
        terrain_heights_begin(world, terrain, &th);
        float3 at = float3_sub(worm[0].start, (float3) { way.x * 6, 0, way.z * 6 });
        at.y = terrain_height_at(&th, (int2) { (int) floorf(at.x), (int) floorf(at.z) }) + 2;
        zox_log("[tst] cave_view: mouth at [%.0f %.0f %.0f], [%i] segments", worm[0].start.x, worm[0].start.y, worm[0].start.z,
            zox_tst_cavev_worm.length);
        zox_tst_cavev_stand(world, character, at, way, block, -0.5f);
        return 0;
    }
    if (zox_current_time - zox_tst_dview_time < 3) {
        return 0;
    }
    if (zox_tst_cavev_stage == 1) {
        zox_tst_ui_capture("cave_mouth.png");
        zox_tst_cavev_stage++;
        return 0;
    }
    if (zox_tst_cavev_stage == 2) {
        // its first segment on past the slope down, glow stones set in its walls
        int i = 3;
        while (i < zox_tst_cavev_worm.length - 4 && worm[i].end.y < worm[i].start.y - 0.5f) {
            i++;
        }
        const float3 way = float3_sub(worm[i + 2].end, worm[i].start);
        const entity glow = zox_get_child_by_id(world, zox_get_link(world, character, RealmLink), zox_id(BlockGlowStone));
        const float3 side = float3_normalize((float3) { -way.z, 0, way.x });
        for (byte k = 0; k < 3; k++) {
            const int3 stone = zox_tst_cave_block(float3_add(worm[i + k].end, float3_scale(side, (k % 2 ? -1 : 1) * (worm[i + k].radius + 0.5f))));
            const int3 chunk_position = block_position_to_positionc(stone, byte3_single(16));
            const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, chunk_position);
            if (zox_valid(chunk) && zox_valid(glow)) {
                VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_getv(glow, BlockIndex),
                    .position = int3_to_byte3(int3_sub(stone, int3_scale(chunk_position, 16))) });
            }
        }
        float3 at = worm[i].start;
        at.y -= worm[i].radius - 2;
        zox_tst_cavev_stand(world, character, at, way, block, 0);
        return 0;
    }
    if (zox_tst_cavev_stage == 3) {
        zox_tst_ui_capture("cave_tunnel.png");
        zox_tst_cavev_stage++;
        return 0;
    }
    return 1;
}

void zox_tst_cave_view_check(ecs* world) {
    (void) world;
    dispose_CaveSegments(&zox_tst_cavev_worm);
}

void zox_tsts_zoxel_caves(ecs* world) {
    (void) world;
    zox_tst_add("cave_view", zox_tst_cave_view_ready, zox_tst_cave_view_check, 180);
    zox_tst_set_tool("cave_view");  // bsh/tools/view_cave.sh
}
