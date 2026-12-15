// tst: xr_liquid, a water block drawn in the simulator's eyes (fun/eye_render.c), as liquid_smoke on the desktop
//  - liquid_smoke's fixture (a chunk3 parent, no game or player) on --xr-sim's setup: the xr camera roams to look at
//    the block's chunk, 2 blocks off
//  - screenshots both eyes without the block, then with it: the left eye's middle changed (the water drew over it)
//  - run: bash bsh/tst.sh xr_liquid
byte zox_tst_xr_liquid_stage = 0;
uint zox_tst_xr_liquid_drawn = 0;
const char* zox_tst_xr_liquid_files[2] = { "xr_liquid_before.bmp", "xr_liquid.bmp" };

void zox_tst_xr_liquid_setup() {
    zox_tst_liquid_smoke_setup();
    zox_xr_sim = 1;
    zox_xr_active = 1;
    zox_huds3D = 1;
}

byte zox_tst_xr_liquid_ready(ecs* world) {
    if (!zox_valid(xr_camera)) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_xr_liquid_stage);
    const entity chunk = zox_tst_chunk_at(world, int3_zero);
    switch (zox_tst_xr_liquid_stage) {
        case 0: {
            // 2 blocks off the block's +z side, a quarter up, looking at it (-z ahead)
            const float3 target = voxel_to_real_position((int3) { 8, 8, 8 }, 0.5f, 0.5f);
            zox_setv(xr_camera, Position3D, float3_add(target, ((float3) { 0, 0.25f, 2.0f })));
            zox_setv(xr_camera, Rotation3D, float4_identity);
            xr_script_head_euler = float3_zero;
            zox_tst_lids_make_void(world, xr_camera);
            zox_tst_xr_liquid_stage = 1;
            return 0;
        }
        case 1: case 3: {
            zox_tst_waiting = "the chunk to settle and draw";
            if (zox_tst_chunks_busy(world, zox_tst_chunks_parent) || zox_screenshot_request[0]) {
                return 0;
            }
            if (zox_tst_xr_liquid_stage == 3) {
                zox_tst_waiting = "the active liquid mesh to draw and finish fading in";
                const entity material = get_chunk_material(world, chunk, zox_block_material_liquid);
                const entity mesh = zox_valid(material) ? zox_get_link(world, material, ActiveMesh) : 0;
                if (!zox_valid(mesh) || zox_has(mesh, Disabled) || zox_has(mesh, MeshFading) ||
                    zox_drawn_chunks == zox_tst_xr_liquid_drawn)
                {
                    return 0;
                }
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s",
                zox_tst_path(zox_tst_xr_liquid_files[zox_tst_xr_liquid_stage / 2]));
            zox_tst_xr_liquid_stage++;
            return 0;
        }
        case 2: {
            zox_tst_waiting = "the screenshot without the block";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            const byte block = zox_tst_chunks_block(world, zox_block_material_liquid, 0);
            zox_tst_check(block, "the realm has no liquid block");
            if (!block) {
                return 1;
            }
            a_VoxelNodeQueue(zox_getm(chunk, VoxelNodeQueue), (VoxelNodeUpdate) { .value = block, .position = { 8, 8, 8 } });
            zox_tst_xr_liquid_drawn = zox_drawn_chunks;
            zox_log("[tst] xr_liquid meshed on the [%s]", chunk_material_gpu(zox_block_material_liquid) && zox_gpu_compute_supported() ? "gpu" : "cpu");
            zox_tst_xr_liquid_stage = 3;
            return 0;
        }
        default:
            zox_tst_waiting = "the screenshot with the block";
            return !zox_screenshot_request[0];
    }
}

void zox_tst_xr_liquid_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_liquid_stage == 4, "stopped at stage [%i]", zox_tst_xr_liquid_stage);
    int2 sizes[2];
    byte* pixels[2];
    for (byte i = 0; i < 2; i++) {
        pixels[i] = zox_load_bmp(zox_tst_path(zox_tst_xr_liquid_files[i]), &sizes[i]);
        zox_tst_check(pixels[i], "no %s screenshot", zox_tst_xr_liquid_files[i]);
    }
    if (pixels[0] && pixels[1] && sizes[0].x == sizes[1].x && sizes[0].y == sizes[1].y) {
        // the left eye's middle: changed by the block
        const int2 size = sizes[0];
        int changed = 0, total = 0;
        for (int y = size.y * 3 / 8; y < size.y * 5 / 8; y++) {
            for (int x = size.x * 3 / 16; x < size.x * 5 / 16; x++) {
                changed += zox_tst_pixel_difference(zox_tst_pixel(pixels[0], size, x, y), zox_tst_pixel(pixels[1], size, x, y)) > 12;
                total++;
            }
        }
        zox_log("[tst] [metric] xr_liquid the left eye's middle changed [%i] of [%i] pixels", changed, total);
        zox_tst_check(changed > total / 4, "the water block changed [%i] of [%i] of the left eye's middle, not drawn", changed, total);
    }
    free(pixels[0]);
    free(pixels[1]);
}

void zox_tsts_xr_liquid(ecs* world) {
    (void) world;
    zox_tst_add("xr_liquid", zox_tst_xr_liquid_ready, zox_tst_xr_liquid_check, 60);
    zox_tst_set_setup("xr_liquid", zox_tst_xr_liquid_setup, 1);
    zox_tst_set_app("xr_liquid");
}
