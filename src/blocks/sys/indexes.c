// a realm's blocks, and its biomes' under them, in its children's order
static void collect_realm_blocks(ecs* world, BlockLinks* blocks, entity e) {
    if (zox_has(e, Block)) {
        add_to_BlockLinks(blocks, e);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            collect_realm_blocks(world, blocks, it.entities[i]);
        }
    }
}

// NOTE: Sets all Realm Block Indexes after dirty
void realm_blocks_dirty_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BlockLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(BlockLinks, blocks);
        resize_BlockLinks(blocks, 0);
        collect_realm_blocks(world, blocks, e);
        if (dbg_log) {
            zox_log("Realm Blocks Dirty [%s] Blocks [%i]",
                zox_get_name(e),
                blocks->length);
        }
        for (int j = 0; j < blocks->length; j++) {
            entity block = blocks->value[j];
            zox_setv(block, BlockIndex, j + 1);
            if (dbg_log) {
                zox_log(" - Realm Block [%s]:[%i]",
                    zox_get_name(block),
                    j + 1);
            }
        }
        zox_remove(e, BlocksDirty);
        zox_add(e, BlocksTilemapUpdate);
        zox_add(e, BlockTableDirty);
    }
    zox_sys_on_end();
} zoxd_system(realm_blocks_dirty_system);
