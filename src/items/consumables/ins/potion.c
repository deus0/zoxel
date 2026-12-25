// a potion: a consumable drunk in sips (ItemDrink), restoring stat by value; its model a jar (spawn_model_nodegraph_potion)
//  of glass, the stat's colour inside (its realm stat's ColorRGB), a cork; its graph kept (NodeGraphLink) to run its
//  held jar's level
entity spawn_item_potion(ecs* world, entity realm, const char* name, entity stat, float value, color glass, color cork,
    byte depth, lint seed)
{
    const color liquid = color_rgb_to_color(zox_getv(stat, ColorRGB));
    const entity graph = spawn_model_nodegraph_potion(world, realm, glass, liquid, cork);
    const entity material = spawn_vox_material_see_through(world, 0.4f);
    zox_set_parent(world, material, realm);
    const model_materials materials = { potion_materials, sizeof(potion_materials), material };
    const entity model = spawn_blueprint_models_materials(world, realm, graph, seed, name, depth, 1, &materials, vox_model_scale).y;
    const entity e = spawn_item_consumable(world, realm, name, model, small_model_icon_depth(depth), model,
        direction_front, stat, value, 0);
    zox_add(e, ItemDrink);
    zox_link(world, e, NodeGraphLink, graph);
    zox_setv(e, SwingTime, 1.6f);   // sips
    return e;
}
