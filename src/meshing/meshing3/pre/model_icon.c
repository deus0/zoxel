// models' icons' graph, every icon's: cleared, a glow (its "glow"'s alpha 0: none), its "model" from its "side", shaded
//  by its depths, outlined; run by each with its own values (texture_stack_values)
#define model_icon_glow_radius 1.1f

entity spawn_texture_graph_model_icon(ecs* world) {
    const entity graph = texture_graph(world, "texture_model_icon");
    const entity model = spawn_node_variable(world, graph, "model");
    const entity side = texture_graph_byte(world, graph, "side", direction_front);
    texture_graph_color(world, graph, "glow", color_clear);
    texture_graph_color(world, graph, "outline", color_black);
    entity last = 0;
    texture_node_color(world, texture_graph_node(world, graph, &last, zox_id(FillNode)), zox_id(PinColor), color_clear);
    const entity glow = texture_graph_node(world, graph, &last, zox_id(GlowNode));
    texture_node_wire(world, graph, glow, zox_id(PinColor), "glow");
    texture_node_float(world, glow, zox_id(PinRadius), model_icon_glow_radius);
    const entity bake = texture_graph_node(world, graph, &last, zox_id(ModelBakeNode));
    spawn_node_input_named(world, bake, zox_id(PinA), "model", model, 0);
    spawn_node_input_named(world, bake, zox_id(PinB), "side", side, 0);
    texture_node_shade(world, texture_graph_node(world, graph, &last, zox_id(ShadeNode)), texture_shade_light,
        texture_shade_dark, texture_shade_rim);
    const entity outline = texture_graph_node(world, graph, &last, zox_id(OutlineNode));
    texture_node_wire(world, graph, outline, zox_id(PinColor), "outline");
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// the graph editor's create menu: hook its model with the "model" input
static entity spawn_model_bake_default(ecs* world) {
    const entity node = spawn_texture_graph_step(world, zox_id(ModelBakeNode), 0);
    spawn_node_input_named(world, node, zox_id(PinA), "model", 0, 0);
    const entity side = spawn_node_input_named(world, node, zox_id(PinB), "side", 0, 0);
    zox_setv(side, ByteValue, direction_front);
    return node;
}

// a texture drawn by graph from its model (ModelLink), its instances to draw from the start (Generate, inherited)
entity spawn_prefab_model_icon(ecs* world, entity prefab, entity graph) {
    zox_prefab_child(prefab);
    zox_prefab_name("model_icon");
    zox_add(e, VoxTexture);
    zox_set(e, VoxBakeSide, { direction_front });
    zox_setv(e, GlowColor, color_clear);
    zox_set(e, TextureDepth, { 0 });
    set_texture_graph(world, e, graph);
    add_texture_step(zox_id(ModelBakeNode), model_bake_step);
    add_graph_node_kind("model bake", zox_id(TextureGraph), spawn_model_bake_default);
    return e;
}
