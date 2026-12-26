// a block's models: a group of count, each its own seed, a place takes one by where it is (spawn_block_vox_instanced)
#define block_variants_max 8
static entity spawn_model_variants(ecs* world, entity realm, const char* name, entity graph, color fill, lint seed, byte count,
    entity* first)
{
    const byte max_depth = block_model_depth();
    const entity group = zox_ins(world, prefab_model_group);
    zox_set_unique_name(group, name);
    zox_setv(group, MaxRenderDepth, max_depth);
    zox_set_parent(world, group, realm);
    for (byte i = 0; i < count; i++) {
        const entity model = spawn_model_lods_generated(world, 0, name, graph, fill, max_depth, seed_of(seed, name, i));
        zox_set_parent(world, model, group);
        *first = i ? *first : model;
    }
    return group;
}
