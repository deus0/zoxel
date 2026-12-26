// a tree grown of fine voxels in its wood and leaves' colours (trees/ins/tree.c, doc/design/trees.md): its block its trunk's
//  lowest, the rest of its trunk fillers (vegetation/fun/trees.c plants them). It breaks into its wood (items/sys/items_blocks.c)
//  - zoxel_tree_variants shared looks a wood has, one of them for a place; up close each its own of that look
#define zoxel_tree_reach 3      // blocks: crowns are 5 to 8 wide

entity spawn_zoxel_block_tree(ecs* world, entity realm, lint set_seed) {
    const lint seed = seed_of(set_seed, "grown tree", 0);
    const color wood = zoxel_wood_color(world, realm, set_seed), leaves = zoxel_leaves_color(world, realm, set_seed);
    const entity group = zox_ins(world, prefab_model_group);
    zox_set_unique_name(group, "model_group_tree");
    zox_setv(group, MaxRenderDepth, tree_shared_depth);
    zox_set_parent(world, group, realm);
    for (byte i = 0; i < zoxel_tree_variants; i++) {
        const entity model = spawn_zoxel_tree_model(world, 0, wood, leaves, tree_shared_depth, seed_of(seed, "tree look", i));
        zox_set_parent(world, model, group);
    }
    const entity e = spawn_block_vox_meta(world, (SpawnBlock) { .name = "tree", .prefab = prefab_block_base,
        .prefab_world_block = prefab_block_vox_instanced, .model_type = zox_block_vox, .tag = zox_id(BlockVox), .color = wood });
    zox_set_parent(world, e, realm);
    zox_set_link(world, e, ModelLink, group);
    zox_setv(e, BlockCollider, zox_block_solid);
    zox_setv(e, BlockHealth, wood_health);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    zox_add(e, BlockTree);
    zox_setv(e, BlockSize, ((int3) { 1, tree_blocks, 1 }));
    zox_setv(e, Radius, zoxel_tree_reach);
    zox_link(world, e, BlockUniqueGraph, zoxel_tree_graph(world));
    zox_setv(e, BlockUniqueColor, 0.12f);
    return e;
}
