// a drink's held jar's level: its own model, a child of the held mesh, its graph (NodeGraphLink) run again at the
//  level (potion_model_run), the held mesh and its glass following its meshes (mesh_clone_follow)

// the level after mark of marks (its last lowered: the next full, or empty with none left)
static inline float drink_level(byte mark, byte marks, int left) {
    return mark < marks ? 1 - mark / (float) (marks - 1) : (left ? 1 : 0);
}

// the hand's mesh of a model: a clone of its mesh, or of its own model's (the clone's child)
static entity held_item_mesh(ecs* world, entity hand, entity source) {
    entity found = 0;
    iter it = zox_children(world, hand);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            const entity cloned = zox_get_link(world, it.entities[i], MeshCloneLink);
            const entity model = zox_valid(cloned) ? zox_get_parent(world, cloned) : 0;
            if (zox_valid(model) && (model == source || zox_get_parent(world, model) == it.entities[i])) {
                found = it.entities[i];
            }
        }
    }
    return found;
}

// a held item's own model, its held mesh's child (made the first time, the held mesh and its glass following it);
//  0 if it isn't held (no hand) or has no graph
static entity held_item_own_model(ecs* world, entity user, entity item) {
    const entity skeleton = get_skeleton(world, user);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    const entity source = zox_get_link(world, item, ModelLink);
    const entity held = zox_valid(hand) && zox_valid(source) ? held_item_mesh(world, hand, source) : 0;
    const entity mesh = zox_valid(held) ? zox_get_link(world, held, MeshCloneLink) : 0;
    if (!zox_valid(mesh) || !zox_valid(source) || !zox_valid(zox_get_link(world, item, NodeGraphLink))) {
        return 0;
    }
    if (zox_get_parent(world, mesh) != source) {
        return zox_get_parent(world, mesh);     // following its own already
    }
    const byte depth = zox_getv(source, NodeDepth), shown = zox_getv(mesh, RenderDepth);
    ModelLods lods = { 0 }, see_through = { 0 };
    const entity model = spawn_vox_lods(world, held, "held", depth, &lods);
    zox_setv(model, Seed, zox_getv(source, Seed));
    if (zox_has(source, MaterialIDs)) {
        const MaterialIDs* ids = zox_get(source, MaterialIDs);
        const entity material = zox_get_link(world, mesh_see_through_of(world, mesh), MaterialLink);
        set_new_vox_lods_materials(world, model, depth, ids->value, ids->length, material, &see_through);
    }
    mesh_clone_follow(world, held, lods.value[shown]);
    const entity glass = zox_get_child_by_id(world, held, zox_id(TransparentMesh));
    if (zox_valid(glass) && see_through.value[shown]) {
        mesh_clone_follow(world, glass, see_through.value[shown]);
    }
    return model;
}

// the held jar's liquid at level (0 empty, 1 full)
void drink_level_set(ecs* world, entity user, entity item, float level) {
    const entity model = held_item_own_model(world, user, item);
    if (model) {
        potion_model_run(world, zox_get_link(world, item, NodeGraphLink), model, level);
    }
}
