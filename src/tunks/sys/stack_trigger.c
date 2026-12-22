// A tunk's maps done (core Generating removed, its modules' work ended: src/_/fun/generate.c): its chunks to be the
//  size of their new voxels (UpdateBlockScale)
// TODO: Just Generate here instead of the roundabout way to update chunks
void tunk_generated_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Chunk3Stack);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(Chunk3Stack, stack);
        for (int k = 0; k < stack->length; k++) {
            entity chunk3 = stack->value[k];
            if (!zox_valid(chunk3)) {
                continue;
            }
            zox_add(chunk3, UpdateBlockScale);
        }
    }
}

// A tunk simulated finer while its maps generated (TunkLodPending, its new SimulationLod: the stream,
//  terrains/voxel/sys/stream.c) starts it again at that lod once they're done
void tunk_lod_pending_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SimulationLod);
    zox_sys_out(TunkLod);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SimulationLod, simulation);
        zox_sys_o(TunkLod, lod);
        if (zox_has(e, Generating)) {
            continue;
        }
        const byte depth = zox_getv(zox_get_parent(world, e), NodeDepth);
        lod->value = byte_max(lod->value, depth - simulation->value);
        zox_remove(e, TunkLodPending);
        zox_add(e, Generating);
    }
    zox_sys_on_end();
} zoxd_system(tunk_lod_pending_system);
