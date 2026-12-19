static inline int2 anchor_size_of(int2 parent_size, float2 anchor) {
    return (int2) { ceil(parent_size.x * anchor.x), ceil(parent_size.y * anchor.y) };
}

void anchor_size_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(AnchorSize);
    zox_sys_out(LayoutSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(AnchorSize, anchor);
        zox_sys_o(LayoutSize, size);
        entity parent = zox_get_parent(world, e);
        if (!zox_valid(parent) ||
            !zox_has(parent, LayoutSize))
        {
            continue;
        }
        size->value = anchor_size_of(zox_getv(parent, LayoutSize), anchor->value);
    }
    zox_sys_on_end();
} zoxd_system(anchor_size_system);

// a parent resized (a window's body): its children sized from it (AnchorSize, a map's view) follow, and theirs
void anchor_size_children_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, parent_size);
        iter it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                const entity child = it2.entities[j];
                if (!zox_has(child, AnchorSize) || !zox_has(child, LayoutSize)) {
                    continue;
                }
                const int2 size = anchor_size_of(parent_size->value, zox_getv(child, AnchorSize));
                if (!int2_equals(size, zox_getv(child, LayoutSize))) {
                    zox_setv(child, LayoutSize, size);
                    zox_add(child, LayoutSizeDirty);
                }
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(anchor_size_children_system);
