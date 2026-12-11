// A fixture: a character with a skeleton, no game, no player
//  - a realm of its own (world_only.c), the character spawned in the void far from the menu's scene, or on a terrain
//      when given one (i.e. the air chunk's, src/terrains/voxel/tst/air_chunk.c); no generated body parts needed
//  - register the test with zox_tst_set_setup(name, NULL, 1): it runs on the menus
//  - held still by the test if it needs (no ground in the void)
entity zox_tst_body = 0;
int zox_tst_body_frames = 0;

// the character once its skeleton is there, 0 until then
entity zox_tst_body_ready(ecs* world, entity terrain, float3 position) {
    zox_tst_body_frames++;
    if (!zox_tst_world_ready(world)) {
        return 0;
    }
    const entity realm = zox_tst_world_realm;
    if (!zox_tst_body) {
        prefab_characters3_add_voxels(world);
        // in the void: the world's own terrain, nothing streams there, so no chunks to be in (systems want one linked)
        zox_tst_body = spawn_character3(world, prefab_character3_skeleton, realm, terrain ? terrain : zox_tst_world_terrain,
            666, 0, 0, position, quaternion_identity, "tst_body");
        // The generated body is 0.81 blocks wide and 1.969 tall; no model is needed for its collision volume.
        zox_setv(zox_tst_body, BlockScale, 0.5f);
        zox_setv(zox_tst_body, Bounds3D, ((float3) { 0.2025f, 0.49225f, 0.2025f }));
        // shared player-character pose paths, without a player's controls
        zox_add(zox_tst_body, PlayerCharacter);
        zox_tst_body_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the character's skeleton";
    return zox_valid(zox_get_link(world, zox_tst_body, SkeletonLink)) ? zox_tst_body : 0;
}

// a voxel of a chunk (its local position), as its octree holds it now: a test waits on its queued edits landing
static inline byte zox_tst_chunk_voxel(ecs* world, entity chunk, byte3 at) {
    return getv_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), at);
}
