// a sign's block vox spawned: its words drawn
void sign_spawned_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        sign_draw(world, e);
    }
}

// Enter in its field (TextInputSubmitted), as its button
void sign_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity window = zox_get_parent_by_id(world, e, zox_id(SignWindow));
        if (zox_valid(window)) {
            zox_remove(e, TextInputSubmitted);
            sign_confirm(world, zox_get_link(world, window, PlayerLink));
        }
    }
}

void zox_events_signs(ecs* world) {
    zox_on_add(sign_spawned_event, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
    zox_on_add(sign_submit_event, [none] texts.TextInputSubmitted);
}
