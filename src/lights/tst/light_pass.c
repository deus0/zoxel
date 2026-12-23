// tst: light_pass, a block's BlockLightPass: 0 stops light, 1 passes it, 2 (block_light_pass_open) passes it only
//  while the block is switched on in its chunk's ActiveOctree (lights3: light_stops, light_voxel_opened, light_voxel_shut)
//  - no terrain or player: a sealed box of solid blocks in the middle chunk { 0, 0, 0 } (chunk3_parent.c), the
//    inside x 3 to 9, y 5, z 7, a glow stone (light 230) at x 9, the tested block at x 6 dividing it
//  - each step waits for its chunks to settle (lit, meshed), not a time
//  - the tested block at x 6: solid, then broken and a window (BlockLightPass 1), then the gate (block_light_pass_open) shut,
//    opened (set_ActiveOctree, light_voxel_opened) and shut again (light_voxel_shut)
//  - the near side (x 8, beside the glow stone) is always lit; the far side (x 4) sees the light only through the
//    window and the opened gate
//  - run: bash bsh/tst.sh light_pass
byte zox_tst_lpass_stage = 0;
entity zox_tst_lpass_chunk = 0;
byte zox_tst_lpass_solid[2];      // the tested block solid: far (x 4), near (x 8)
byte zox_tst_lpass_window[2];     // the tested block a window
byte zox_tst_lpass_gate_off[2];   // the gate shut
byte zox_tst_lpass_gate_on[2];    // the gate opened (on in its chunk's ActiveOctree)
byte zox_tst_lpass_gate_shut[2];  // the gate shut again

// a glow stone's light is in the blocks' channel (BlockLightOctree), not the sky's
static inline void zox_tst_lpass_read(ecs* world, byte* lights) {
    const byte depth = zox_getv(zox_tst_lpass_chunk, NodeDepth);
    lights[0] = getv_LightOctree(zox_get(zox_tst_lpass_chunk, BlockLightOctree), depth, (byte3) { 4, 5, 7 });
    lights[1] = getv_LightOctree(zox_get(zox_tst_lpass_chunk, BlockLightOctree), depth, (byte3) { 8, 5, 7 });
}

// queues the tested block at x 6, y 5, z 7 as value
static inline void zox_tst_lpass_tested(ecs* world, byte value) {
    a_VoxelNodeQueue(zox_getm(zox_tst_lpass_chunk, VoxelNodeQueue),
        (VoxelNodeUpdate) { .value = value, .position = (byte3) { 6, 5, 7 } });
}

// the window block's BlockIndex (BlockLightPass 1, BlockWindow tag), 0 if none
static inline byte zox_tst_lpass_window_index(ecs* world) {
    const BlockLinks* blocks = zox_get(zox_tst_chunks_realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        const entity block = blocks->value[i];
        if (zox_valid(block) && zox_has(block, BlockWindow)) {
            return zox_getv(block, BlockIndex);
        }
    }
    return 0;
}

byte zox_tst_light_pass_ready(ecs* world) {
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_lpass_stage);
    const byte solids = zox_tst_chunks_block(world, zox_block_material_solid, 0);
    const byte glow = zox_tst_chunks_block(world, zox_block_material_solid, 230);
    switch (zox_tst_lpass_stage) {
        case 0: {
            zox_tst_lpass_chunk = zox_tst_chunk_at(world, (int3) { 0, 0, 0 });
            // the sealed box: walls at x 2 and 10 (y 4 to 6, z 6 to 8), y 4 and 6 (x 2 to 10, z 6 to 8),
            // z 6 and 8 (x 2 to 10, y 4 to 6), the inside air x 3 to 9, y 5, z 7
            VoxelNodeQueue* queue = zox_getm(zox_tst_lpass_chunk, VoxelNodeQueue);
            for (byte y = 4; y <= 6; y++) for (byte z = 6; z <= 8; z++) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solids, .position = (byte3) { 2, y, z } });
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solids, .position = (byte3) { 10, y, z } });
            }
            for (byte x = 2; x <= 10; x++) for (byte z = 6; z <= 8; z++) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solids, .position = (byte3) { x, 4, z } });
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solids, .position = (byte3) { x, 6, z } });
            }
            for (byte x = 2; x <= 10; x++) for (byte y = 4; y <= 6; y++) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solids, .position = (byte3) { x, y, 6 } });
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solids, .position = (byte3) { x, y, 8 } });
            }
            // the tested block solid at x 6, the glow stone after it (case 1)
            zox_tst_lpass_tested(world, solids);
            break;
        }
        case 1:
            a_VoxelNodeQueue(zox_getm(zox_tst_lpass_chunk, VoxelNodeQueue),
                (VoxelNodeUpdate) { .value = glow, .position = (byte3) { 9, 5, 7 } });
            break;
        case 2:
            zox_tst_lpass_read(world, zox_tst_lpass_solid);
            zox_tst_lpass_tested(world, 0);     // broken first, as a player does
            break;
        case 3:
            zox_tst_lpass_tested(world, zox_tst_lpass_window_index(world));
            break;
        case 4:
            zox_tst_lpass_read(world, zox_tst_lpass_window);
            zox_tst_lpass_tested(world, zox_tst_chunks_gate);
            break;
        case 5: {
            zox_tst_lpass_read(world, zox_tst_lpass_gate_off);
            // the gate switched on: its voxel's state first (its chunk's ActiveOctree), then the light runs
            const byte3 position = { 6, 5, 7 };
            const byte depth = zox_getv(zox_tst_lpass_chunk, NodeDepth);
            set_ActiveOctree(zox_getm(zox_tst_lpass_chunk, ActiveOctree), depth, position, 1);
            light_voxel_opened(world, zox_tst_lpass_chunk, position);
            break;
        }
        case 6: {
            zox_tst_lpass_read(world, zox_tst_lpass_gate_on);
            // the gate shut again
            const byte3 position = { 6, 5, 7 };
            const byte depth = zox_getv(zox_tst_lpass_chunk, NodeDepth);
            set_ActiveOctree(zox_getm(zox_tst_lpass_chunk, ActiveOctree), depth, position, 0);
            light_voxel_shut(world, zox_tst_lpass_chunk, position);
            break;
        }
        case 7:
            zox_tst_lpass_read(world, zox_tst_lpass_gate_shut);
            break;
        default:
            return 1;
    }
    zox_tst_lpass_stage++;
    return 0;
}

void zox_tst_light_pass_check(ecs* world) {
    zox_tst_check(zox_tst_lpass_stage == 8, "the chunk3 parent never got lit");
    if (zox_tst_lpass_stage != 8) {
        return;
    }
    const byte* s = zox_tst_lpass_solid;
    const byte* w = zox_tst_lpass_window;
    const byte* o = zox_tst_lpass_gate_off;
    const byte* n = zox_tst_lpass_gate_on;
    const byte* c = zox_tst_lpass_gate_shut;
    zox_log("[tst] [metric] light_pass far (x 4) near (x 8): solid [%i %i], window [%i %i], gate off [%i %i], "
        "gate on [%i %i], gate shut [%i %i]", s[0], s[1], w[0], w[1], o[0], o[1], n[0], n[1], c[0], c[1]);
    // the near side is beside the glow stone: always lit
    zox_tst_check(s[1] > darklight + 100, "solid: the near side is lit [%i], not over [%i]", s[1], darklight + 100);
    zox_tst_check(w[1] > darklight + 100, "window: the near side is lit [%i], not over [%i]", w[1], darklight + 100);
    zox_tst_check(o[1] > darklight + 100, "gate off: the near side is lit [%i], not over [%i]", o[1], darklight + 100);
    zox_tst_check(n[1] > darklight + 100, "gate on: the near side is lit [%i], not over [%i]", n[1], darklight + 100);
    zox_tst_check(c[1] > darklight + 100, "gate shut: the near side is lit [%i], not over [%i]", c[1], darklight + 100);
    // the far side: the solid, the shut gate and the gate shut again stop the light, the window and the opened gate pass it
    zox_tst_check(s[0] <= darklight, "solid: the far side is dark [%i], not at most [%i]", s[0], darklight);
    zox_tst_check(o[0] <= darklight, "gate off: the far side is dark [%i], not at most [%i]", o[0], darklight);
    zox_tst_check(c[0] <= darklight, "gate shut: the far side is dark [%i], not at most [%i]", c[0], darklight);
    zox_tst_check(w[0] > darklight + 40, "window: the far side is lit [%i], not over [%i]", w[0], darklight + 40);
    zox_tst_check(n[0] > darklight + 40, "gate on: the far side is lit [%i], not over [%i]", n[0], darklight + 40);
}
