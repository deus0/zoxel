static inline uint chunk_draw_revision(ecs* world, entity chunk) {
    return zox_valid(chunk) && zox_has(chunk, ChunkDrawRevision) ? zox_getv(chunk, ChunkDrawRevision) : 0;
}

// The depth of the enabled meshes, not RenderDepth's pending target. Open with nothing shown; mixed means a caller
// must wait for one chunk-wide active depth before using it as a neighbour border.
static inline byte chunk_active_depth(ecs* world, entity chunk) {
    if (zox_valid(chunk) && zox_has(chunk, ActiveDepth)) {
        return zox_getv(chunk, ActiveDepth);
    }
    byte drawn = chunk_side_open;
    entity materials[zox_block_materials];
    const uint count = get_chunk_materials(world, chunk, materials);
    for (uint j = 0; j < count; j++) {
        const entity active = zox_get_link(world, materials[j], ActiveMesh);
        if (zox_valid(active) && !zox_has(active, Disabled)) {
            const byte depth = zox_getv(active, RenderDepth);
            if (drawn != chunk_side_open && drawn != depth) {
                return chunk_side_mixed;
            }
            drawn = depth;
        }
    }
    return drawn;
}
