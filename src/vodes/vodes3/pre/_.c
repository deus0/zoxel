// a damaged block's health (fun/block_health.c): its voxel's position in its chunk, its health and health regen stats
//  its children (the realm's, as a character's), its voxel drawn by its crack vox while it's hit (VoxelDrawn)
entity spawn_prefab_block_health(ecs* world) {
    zox_prefab();
    zox_prefab_name("block_health");
    zox_add(e, WorldBlock);
    zox_setv(e, VoxelLocalPosition, byte3_zero);
    return e;
}

// a damaged block's cracks: a vox (prefab_vox, drawn by itself) cloned from its block's model (spawn_block_vox), its
//  voxels cracking frame by frame (models: vox_crack_system), drawn in its voxel's place
entity spawn_prefab_block_crack(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("block_crack");
    zox_add(e, VoxMesh);
    // a hair bigger than its block: the frame or two both draw it as they hand over (sys/block_crack.c), no z fighting
    zox_setv(e, Scale1, 1.004f);
    zox_setv(e, CloneVox, 0);
    zox_setv(e, BlockIndex, 0);
    zox_setv(e, VoxelLocalPosition, byte3_zero);
    zox_setv(e, BlockBrightness, 0);
    zox_setv(e, VoxCracks, 0);
    zox_setv(e, ModelFrame, 255);   // nothing shown yet
    zox_setv(e, ModelFrameTarget, 0);
    zox_setv(e, Rate, block_crack_frame_rate);
    zox_setv(e, Count, block_crack_frames);
    zox_setv(e, Seed, 0);
    zox_setv(e, BlockCrumble, 0);
    zox_setv(e, AnimationStart, 0);
    return e;
}

// a damaged block's textured cracks (the low option, block_vox_cracks off): a see through textured cube over it, its 6
//  sides tiles of one texture (cube2_uvs_sides), its cracks a crack vox's (VoxCracks) drawn on them frame by frame
//  (textures: crack_texture_system)
entity spawn_prefab_block_crack_textured(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("block_crack_textured");
    zox_add(e, TransparentMesh);
    zox_add(e, CrackTexture);
    prefab_set_mesh_uvs_float2(world, e, cube2_uvs_sides, cube2_uvs_length);
    zox_setv(e, TextureSize, ((int2) { zox_crack_sides * zox_crack_side_size, zox_crack_side_size }));
    zox_setv(e, TextureFrames, 0);
    zox_setv(e, TextureFrame, 0);
    zox_setv(e, TextureFrameTarget, 0);
    zox_setv(e, TextureFrameRate, block_crack_frame_rate);
    zox_setv(e, VoxCracks, 0);
    zox_setv(e, Count, block_crack_frames);
    zox_setv(e, Seed, 0);
    zox_setv(e, AnimateTexture, 0);
    zox_setv(e, Alpha, 1);
    return e;
}

// a burning block's flames (eve/fire.c): their colour on it, its streamer lets them out where it is
entity spawn_prefab_block_fire(ecs* world) {
    zox_prefab();
    zox_prefab_name("block_fire");
    zox_add(e, VodeFire);
    zox_add(e, DisableParentTransform);     // its own place, its vode has no turn to go by
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Color, color_white);
    const entity flames = add_prefab_particle3_streamer(world, e, 24, 0.5f, float3_single(0.05f), 1.6f);
    zox_setv(flames, Brightness, 2);    // flames glow, past white they bloom
    zox_link(world, flames, ParticlePrefabLink, prefab_particle3_cube);
    return e;
}

// a smashable block's gaps: a vox of its own model shown in its vode's place, its cracks voxels gone (models:
//  fun/gaps.c), lit as its vode is; hidden till it's meshed (smash_show_system)
entity spawn_prefab_smash_gaps(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("smash_gaps");
    zox_add(e, VoxGaps);
    // Parenting only ties its lifetime to the vode.
    zox_add(e, DisableParentTransform);
    zox_setv(e, Scale1, 1);
    zox_setv(e, SmashChips, 0);
    return e;
}

// a piece of a smashed block: a vox of its own voxels, a body that falls, tumbles and rests (physics3), then goes
entity spawn_prefab_smash_piece(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("smash_piece");
    zox_add(e, VoxMesh);
    zox_add(e, SmashPiece);
    zox_add(e, DisableParentTransform);
    zox_setv(e, BlockBrightness, 0);
    zox_setv(e, Bounds3D, float3_zero);
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Alpha3D, float3_zero);
    zox_setv(e, Gravity3D, zox_default_gravity);
    zox_setv(e, Grounded, 0);
    zox_add(e, Frictioned);
    zox_setv(e, DestroyInTime, 0);
    return e;
}

entity prefab_block_health;
entity prefab_block_crack;
entity prefab_block_crack_textured;
entity prefab_smash_gaps;
entity prefab_smash_piece;
entity prefab_block_fire;

void zox_prefabs_vodes3(ecs* world) {
    prefab_block_health = spawn_prefab_block_health(world);
    prefab_block_crack = spawn_prefab_block_crack(world, prefab_vox);
    prefab_block_crack_textured = spawn_prefab_block_crack_textured(world, prefab_cube_textured);
    prefab_smash_gaps = spawn_prefab_smash_gaps(world, prefab_block_crack);
    prefab_smash_piece = spawn_prefab_smash_piece(world, prefab_vox);
    prefab_block_fire = spawn_prefab_block_fire(world);
}
