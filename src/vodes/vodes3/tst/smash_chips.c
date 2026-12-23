// tst: smash_chips, a smashed block's chips are its voxels (spawn_smash_chips): on a turned model, each a cube the size
//  of a voxel, on the middle of one it had, turned as it, in that voxel's colour and the block's light; no world
//  - run: bash bsh/tst.sh smash_chips
static void zox_tst_smash_chips_check(ecs* world) {
    const byte depth = 3;
    const int length = octree_size(depth);
    const entity model = zox_new();
    zox_add(model, VoxelNode);
    zox_setv(model, NodeDepth, depth);
    ColorRGBs colors = { 0 };
    initialize_ColorRGBs(&colors, 3);
    for (int i = 0; i < 3; i++) {
        colors.value[i] = (color_rgb) { 40 + i * 60, 200 - i * 50, 90 };
    }
    zox_set_ptr(model, ColorRGBs, colors);
    // a tenth of its voxels on a frame, some of them air
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    VoxCracks cracks = { 0 };
    initialize_VoxCracks(&cracks, length * length * length);
    int solid = 0;
    for (int i = 0; i < cracks.length; i++) {
        const byte value = i % 7 ? 1 + i % 3 : 0;
        set_VoxelNode(voxels, depth, (byte3) { i / (length * length), i / length % length, i % length }, value);
        cracks.value[i] = i % 10 ? 255 : 1;
        solid += value && cracks.value[i] == 1;
    }
    const SmashPose pose = { .center = { 3, 40, -7 }, .size = 0.5f, .brightness = 0.6f, .block_brightness = 0.2f,
        .rotation = quaternion_from_axis_angle((float3) { 0, 1, 0 }, 0.7f) };
    const int before = zox_count_types(Particle3D);
    spawn_smash_chips(world, model, &cracks, 0, 1, &pose, 5);
    const int chips = zox_count_types(Particle3D) - before;
    int off = 0, wrong_size = 0, wrong_turn = 0, wrong_colour = 0, wrong_light = 0, not_cubes = 0;
    const entity cube = zox_get_link(world, prefab_particle3_cube, MeshLink);
    zox_each_begin(Particle3D);
        const float3 out = float3_sub(zox_getv(e, Position3D), pose.center);
        const float3 local = float3_scale(float4_rotate_float3(quaternion_inverse(pose.rotation), out), length / pose.size);
        const float3 at = float3_add(local, float3_single(length * 0.5f - 0.5f));      // its voxel's index
        const int3 v = { (int) roundf(at.x), (int) roundf(at.y), (int) roundf(at.z) };
        const byte inside = v.x >= 0 && v.y >= 0 && v.z >= 0 && v.x < length && v.y < length && v.z < length;
        off += !inside || float3_length(float3_sub(at, (float3) { v.x, v.y, v.z })) > 0.001f;
        const byte value = inside ? getv_VoxelNode(voxels, depth, (byte3) { v.x, v.y, v.z }) : 0;
        const color c = zox_getv(e, Color);
        wrong_colour += !value || c.r != colors.value[value - 1].r || c.g != colors.value[value - 1].g || c.b != colors.value[value - 1].b;
        wrong_size += fabsf(zox_getv(e, Scale1) * vox_model_scale - pose.size / length) > 0.00001f;
        const float4 turn = zox_getv(e, Rotation3D);
        wrong_turn += fabsf(turn.y - pose.rotation.y) + fabsf(turn.w - pose.rotation.w) > 0.00001f;
        wrong_light += zox_getv(e, Brightness) != pose.brightness || zox_getv(e, BlockBrightness) != pose.block_brightness;
        not_cubes += !cube || zox_get_link(world, e, MeshLink) != cube;
    zox_each_end();
    zox_tst_check(chips && chips <= solid, "[%i] chips of [%i] voxels", chips, solid);
    zox_tst_check(!off && !wrong_size && !wrong_turn, "[%i] chips aren't on a voxel, [%i] not its size, [%i] not turned as it",
        off, wrong_size, wrong_turn);
    zox_tst_check(!wrong_colour && !wrong_light, "[%i] chips aren't their voxel's colour, [%i] not in its light", wrong_colour, wrong_light);
    zox_tst_check(!not_cubes, "[%i] chips aren't cubes", not_cubes);
    dispose_VoxCracks(&cracks);
    zox_log("[tst] [metric] smash_chips [%i] cubes of [%i] voxels", chips, solid);
    dispose_ColorRGBs(&colors);
    zox_delete(model);
}
