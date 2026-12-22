// chunk_lod_state_characters_update :: when terrain lod updates, update character lods
// RenderDistance set (the observer below) => UpdateEntitiesLod => their RenderDepths
void chunk_entities_lod_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDistance);
    zox_sys_in(ChunkEntities);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDistance, distance);
        zox_sys_i(ChunkEntities, entities);
        for (int j = 0; j < entities->length; j++) {
            entity e2 = entities->value[j];
            if (!(zox_valid(e2) && zox_has(e2, RenderDepth) && zox_has(e2, MaxRenderDepth))) {
                continue;
            }
            byte max_depth = zox_getv(e2, MaxRenderDepth);
            byte new_render_depth = camera_distance_to_npc_render_depth(distance->value, max_depth);
            byte old_render_depth = zox_getv(e2, RenderDepth);
            if (old_render_depth != new_render_depth) {
                zox_setv(e2, RenderDepth, new_render_depth );
                zox_setv(e2, RenderDepthDirty, zox_dirty_trigger);
            }
        }
        zox_remove(e, UpdateEntitiesLod);
    }
    zox_sys_on_end();
} zoxd_system(chunk_entities_lod_system);

// a chunk's distance changed: its entities' lods are work to do, if it has any
void chunk_entities_distance_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, Chunk3) && zox_has(e, ChunkEntities) && zox_get(e, ChunkEntities)->length) {
            zox_add(e, UpdateEntitiesLod);
        }
    }
}
