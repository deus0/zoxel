// texture graphs (doc/plans/texture_nodes.md): a kind's nodes, shared by its textures (NodeGraphLinker, NodeGraphLink:
//  core Generate queues it, nodes/sys/linker.c); never written: each run by its stack (sys/draw.c), all at once, its
//  variables its texture's own values (texture_stack_values)
//  - a node draws on its "texture" input, out its "texture" output, the next node's input: target to the output node
//  - shapes (shapes2) are the graph's, in fractions of the texture: one graph draws every size
#define texture_frame_gradient 0.12f   // a frame's fill lighter and darker by this at its top and bottom
#define texture_frame_accent 1.2f      // its cut corners and inner rule, its outline lighter
#define texture_icon_radius 0.569f     // an icon's circle, of its height (16 of 48 originally)
// a texture's own values of its graph's variables by their names (set once a run, read by place): its colours (a
//  mask's its channels, TextureMask), its frame's sizes, its seed, its model, the side it's of and its glow; returns
//  how many
#define texture_stack_values_max 13
int texture_stack_values(ecs* world, entity texture, StackValue* values) {
    const byte mask = zox_has(texture, TextureMask);
    const color outline = mask ? (color) { 0, texture_mask_base, 0, 255 } :
        zox_has(texture, OutlineColor) ? zox_getv(texture, OutlineColor) : color_black;
    const color fill = mask ? (color) { texture_mask_base, 0, 0, 255 } :
        zox_has(texture, FillColor) ? zox_getv(texture, FillColor) : color_white;
    const int thickness = zox_has(texture, OutlineThickness) ? zox_getv(texture, OutlineThickness) : 0;
    const int corner = zox_has(texture, FrameCorner) ? zox_getv(texture, FrameCorner) : 0;
    const int2 size = zox_has(texture, TextureSize) ? zox_getv(texture, TextureSize) : int2_zero;
    const int rule = thickness + 2;
    const StackValue own[texture_stack_values_max] = {
        { "fill", { .c = fill } },
        { "outline", { .c = outline } },
        { "accent", { .c = texture_shade(outline, texture_frame_accent) } },
        { "thickness", { .b = int_min(thickness, 255) } },
        { "thickness_inner", { .b = int_min(thickness + 1, 255) } },
        { "corner", { .b = int_min(corner, 255) } },
        { "corner_outer", { .b = int_min(corner + thickness, 255) } },
        { "rule", { .b = int_min(rule, 255) } },
        { "rule_width", { .b = size.x > rule * 4 && size.y > rule * 4 } },
        { "seed", { .i = zox_has(texture, Seed) ? (int) zox_getv(texture, Seed) : 0 } },
        { "model", { .e = zox_get_link(world, texture, ModelLink) } },
        { "side", { .b = zox_has(texture, VoxBakeSide) ? zox_getv(texture, VoxBakeSide) : 0 } },
        { "glow", { .c = zox_has(texture, GlowColor) ? zox_getv(texture, GlowColor) : color_clear } } };
    memcpy(values, own, sizeof(own));
    return texture_stack_values_max;
}

entity texture_graph(ecs* world, const char* name) {
    const entity graph = spawn_nodegraph(world, 0, name);
    zox_add(graph, TextureGraph);
    zox_add(graph, NodeGraphStacked);   // its textures drawn by its stack (sys/draw.c)
    zox_add(graph, GraphStack);
    spawn_node_variable(world, graph, node_graph_target);
    return graph;
}

entity texture_graph_color(ecs* world, entity graph, const char* name, color value) {
    const entity e = spawn_node_variable(world, graph, name);
    zox_setv(e, ColorValue, value);
    return e;
}

entity texture_graph_byte(ecs* world, entity graph, const char* name, byte value) {
    const entity e = spawn_node_variable(world, graph, name);
    zox_setv(e, ByteValue, value);
    return e;
}

static entity texture_graph_int(ecs* world, entity graph, const char* name, int value) {
    const entity e = spawn_node_variable(world, graph, name);
    zox_setv(e, IntValue, value);
    return e;
}

entity spawn_texture_graph_step(ecs* world, entity tag, entity source) {
    const entity e = spawn_node_leaf(world, prefab_node);
    zox_add_id(e, tag);
    spawn_node_input(world, e, zox_id(PinTexture), source, 0);
    if (tag != zox_id(TextureOutputNode)) {
        spawn_node_output_in_place(world, e, zox_id(PinTexture));   // drawn on: no value per run
    }
    return e;
}

// The graph's next texture input comes from the preceding output or its target variable.
entity texture_graph_node(ecs* world, entity graph, entity* last, entity tag) {
    const entity source = *last ? find_node_pin(world, *last, zox_id(NodeOutput), zox_id(PinTexture)) :
        find_node_variable(world, graph, node_graph_target);
    const entity e = spawn_texture_graph_step(world, tag, source);
    new_link_single_node(world, *last ? *last : graph, e);
    *last = e;
    return e;
}

// a node's input holding its own value
void texture_node_color(ecs* world, entity node, entity role, color value) {
    const entity e = spawn_node_input(world, node, role, 0, 0);
    zox_setv(e, ColorValue, value);
}

void texture_node_float(ecs* world, entity node, entity role, float value) {
    const entity e = spawn_node_input(world, node, role, 0, 0);
    zox_setv(e, FloatValue, value);
}

static entity spawn_texture_fill_default(ecs* world) {
    const entity node = spawn_texture_graph_step(world, zox_id(FillNode), 0);
    texture_node_color(world, node, zox_id(PinColor), color_white);
    return node;
}

static entity spawn_texture_vary_default(ecs* world) {
    const entity node = spawn_texture_graph_step(world, zox_id(VaryNode), 0);
    const entity amount = spawn_node_input(world, node, zox_id(PinAmount), 0, 0);
    const entity seed = spawn_node_input(world, node, zox_id(PinSeed), 0, 0);
    zox_setv(amount, ByteValue, 24);
    zox_setv(seed, IntValue, 0);
    return node;
}

static entity spawn_texture_border_default(ecs* world) {
    const entity node = spawn_texture_graph_step(world, zox_id(BorderNode), 0);
    texture_node_color(world, node, zox_id(PinColor), color_black);
    const entity width = spawn_node_input(world, node, zox_id(PinWidth), 0, 0);
    zox_setv(width, ByteValue, 1);
    return node;
}

static entity spawn_texture_glow_default(ecs* world) {
    const entity node = spawn_texture_graph_step(world, zox_id(GlowNode), 0);
    texture_node_color(world, node, zox_id(PinColor), (color) { 255, 255, 255, 128 });
    texture_node_float(world, node, zox_id(PinRadius), 1);
    return node;
}

// a shade node's amounts (gen/shade.c)
void texture_node_shade(ecs* world, entity node, float light, float dark, float rim) {
    texture_node_float(world, node, zox_id(PinLight), light);
    texture_node_float(world, node, zox_id(PinDark), dark);
    texture_node_float(world, node, zox_id(PinRim), rim);
}

static entity spawn_texture_shade_default(ecs* world) {
    const entity node = spawn_texture_graph_step(world, zox_id(ShadeNode), 0);
    texture_node_shade(world, node, texture_shade_light, texture_shade_dark, texture_shade_rim);
    return node;
}

static entity spawn_texture_output_default(ecs* world) {
    return spawn_texture_graph_step(world, zox_id(TextureOutputNode), 0);
}

// a node's input wired to its graph's variable name
void texture_node_wire(ecs* world, entity graph, entity node, entity role, const char* name) {
    wire_node_input(world, node, role, find_node_variable(world, graph, name));
}

// a fill shape2 node over a linked shape (0 the whole texture), its colour the graph's variable
static entity texture_graph_fill_shape(ecs* world, entity graph, entity* last, entity shape, const char* color_name) {
    const entity e = texture_graph_node(world, graph, last, zox_id(FillShape2Node));
    if (shape) {
        spawn_node_input(world, e, zox_id(PinShape), 0, shape);
    }
    texture_node_wire(world, graph, e, zox_id(PinColor), color_name);
    return e;
}

entity spawn_texture_graph_fill(ecs* world) {
    const entity graph = texture_graph(world, "texture_fill");
    texture_graph_color(world, graph, "fill", color_white);
    entity last = 0;
    texture_node_wire(world, graph, texture_graph_node(world, graph, &last, zox_id(FillNode)), zox_id(PinColor), "fill");
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// a frame: cleared, its cut corners' outline lighter (accent), its outline (cut further in, by its thickness), its fill
//  inset by its thickness (a gradient), a bevel on its first ring, a rule (big frames)
entity spawn_texture_graph_frame(ecs* world) {
    const entity graph = texture_graph(world, "texture_frame");
    texture_graph_color(world, graph, "fill", color_white);
    texture_graph_color(world, graph, "outline", color_black);
    texture_graph_color(world, graph, "accent", color_black);
    texture_graph_byte(world, graph, "thickness", 1);
    texture_graph_byte(world, graph, "corner", 0);
    texture_graph_byte(world, graph, "corner_outer", 1);
    texture_graph_byte(world, graph, "rule", 3);
    texture_graph_byte(world, graph, "rule_width", 0);
    entity last = 0;
    texture_node_color(world, texture_graph_node(world, graph, &last, zox_id(FillNode)), zox_id(PinColor), color_clear);
    texture_node_wire(world, graph, texture_graph_fill_shape(world, graph, &last, 0, "accent"), zox_id(PinCorner), "corner");
    texture_node_wire(world, graph, texture_graph_fill_shape(world, graph, &last, 0, "outline"), zox_id(PinCorner), "corner_outer");
    const entity fill = texture_graph_fill_shape(world, graph, &last, 0, "fill");
    texture_node_wire(world, graph, fill, zox_id(PinCorner), "corner");
    texture_node_wire(world, graph, fill, zox_id(PinInset), "thickness");
    const entity gradient = texture_graph_node(world, graph, &last, zox_id(GradientNode));
    texture_node_wire(world, graph, gradient, zox_id(PinCorner), "corner");
    texture_node_wire(world, graph, gradient, zox_id(PinInset), "thickness");
    texture_node_float(world, gradient, zox_id(PinGradient), texture_frame_gradient);
    const entity bevel = texture_graph_node(world, graph, &last, zox_id(BevelNode));
    texture_node_wire(world, graph, bevel, zox_id(PinCorner), "corner");
    texture_node_wire(world, graph, bevel, zox_id(PinInset), "thickness");
    const entity rule = texture_graph_fill_shape(world, graph, &last, 0, "accent");
    texture_node_wire(world, graph, rule, zox_id(PinCorner), "corner");
    texture_node_wire(world, graph, rule, zox_id(PinInset), "rule");
    texture_node_wire(world, graph, rule, zox_id(PinWidth), "rule_width");
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// a circle's outline, its fill inset by its thickness
entity spawn_texture_graph_icon(ecs* world) {
    const entity graph = texture_graph(world, "texture_icon");
    texture_graph_color(world, graph, "fill", color_white);
    texture_graph_color(world, graph, "outline", color_black);
    texture_graph_byte(world, graph, "thickness_inner", 1);
    entity last = 0;
    texture_node_color(world, texture_graph_node(world, graph, &last, zox_id(FillNode)), zox_id(PinColor), color_clear);
    const entity circle = spawn_shape2_circle(world, float2_zero, float2_one, texture_icon_radius);
    zox_set_parent_non_fragment(world, circle, graph);
    texture_graph_fill_shape(world, graph, &last, circle, "outline");
    texture_node_wire(world, graph, texture_graph_fill_shape(world, graph, &last, circle, "fill"), zox_id(PinInset), "thickness_inner");
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// shape filled, its edge outlined, marks (0 none) over it in the outline's colour
static entity texture_graph_outlined(ecs* world, const char* name, entity shape, entity marks) {
    const entity graph = texture_graph(world, name);
    texture_graph_color(world, graph, "fill", color_white);
    texture_graph_color(world, graph, "outline", color_black);
    texture_graph_byte(world, graph, "thickness", 1);
    entity last = 0;
    texture_node_color(world, texture_graph_node(world, graph, &last, zox_id(FillNode)), zox_id(PinColor), color_clear);
    texture_graph_fill_shape(world, graph, &last, shape, "fill");
    const entity outline = texture_graph_node(world, graph, &last, zox_id(OutlineNode));
    texture_node_wire(world, graph, outline, zox_id(PinFill), "fill");
    texture_node_wire(world, graph, outline, zox_id(PinColor), "outline");
    texture_node_wire(world, graph, outline, zox_id(PinThickness), "thickness");
    if (marks) {
        texture_graph_fill_shape(world, graph, &last, marks, "outline");
    }
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// a shaft up to a triangle head, its point at the top
entity spawn_texture_graph_arrow(ecs* world) {
    const entity arrow = spawn_shape2_union(world);
    shape2_union_add(world, arrow, spawn_shape2_box(world, (float2) { 0.35f, 0 }, (float2) { 0.35f, 0.5f }));
    shape2_union_add(world, arrow, spawn_shape2_triangle(world, (float2) { 0, 0.5f }, (float2) { 1, 0.5f }));
    const entity graph = texture_graph_outlined(world, "texture_arrow", arrow, 0);
    zox_set_parent_non_fragment(world, arrow, graph);
    return graph;
}

// two bars crossing at the centre, a third of it wide
entity spawn_texture_graph_plus(ecs* world) {
    const float third = 1 / 3.0f, width = 0.65f - third;  // ends rounding as before ((size - size / 3) / 2 on)
    const entity plus = spawn_shape2_union(world);
    shape2_union_add(world, plus, spawn_shape2_box(world, (float2) { third, 0 }, (float2) { width, 1 }));
    shape2_union_add(world, plus, spawn_shape2_box(world, (float2) { 0, third }, (float2) { 1, width }));
    const entity graph = texture_graph_outlined(world, "texture_plus", plus, 0);
    zox_set_parent_non_fragment(world, plus, graph);
    return graph;
}

// a round head over a jaw, two eyes and a nose
entity spawn_texture_graph_skull(ecs* world) {
    const entity skull = spawn_shape2_union(world), face = spawn_shape2_union(world);
    shape2_union_add(world, skull, spawn_shape2_circle(world, (float2) { 0, 0.14f }, float2_one, 0.4f));
    shape2_union_add(world, skull, spawn_shape2_box(world, (float2) { 0.28f, 0 }, (float2) { 0.44f, 0.4f }));
    shape2_union_add(world, face, spawn_shape2_box(world, (float2) { 0.22f, 0.42f }, (float2) { 0.2f, 0.22f }));
    shape2_union_add(world, face, spawn_shape2_box(world, (float2) { 0.58f, 0.42f }, (float2) { 0.2f, 0.22f }));
    shape2_union_add(world, face, spawn_shape2_box(world, (float2) { 0.45f, 0.24f }, (float2) { 0.1f, 0.1f }));
    const entity graph = texture_graph_outlined(world, "texture_skull", skull, face);
    zox_set_parent_non_fragment(world, skull, graph);
    zox_set_parent_non_fragment(world, face, graph);
    return graph;
}

// a doorway, taller than wide, open in its middle
entity spawn_texture_graph_doorway(ecs* world) {
    const entity door = spawn_shape2_box(world, (float2) { 0.14f, 0 }, (float2) { 0.72f, 1 });
    const entity way = spawn_shape2_box(world, (float2) { 0.42f, 0.28f }, (float2) { 0.16f, 0.44f });
    const entity graph = texture_graph_outlined(world, "texture_doorway", door, way);
    zox_set_parent_non_fragment(world, door, graph);
    zox_set_parent_non_fragment(world, way, graph);
    return graph;
}

entity spawn_texture_graph_water(ecs* world) {
    const entity graph = texture_graph(world, "texture_water");
    texture_graph_color(world, graph, "fill", color_white);
    texture_graph_int(world, graph, "seed", 0);
    entity last = 0;
    const entity water = texture_graph_node(world, graph, &last, zox_id(WaterNode));
    texture_node_wire(world, graph, water, zox_id(PinColor), "fill");
    texture_node_wire(world, graph, water, zox_id(PinSeed), "seed");
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// its "fill" (graybox: its own grey), each pixel's channels varied up to amount (by its seed), then its border:
//  "outline" coloured, "outline_width" wide (set_block_texture_outline)
static entity spawn_texture_graph_vary(ecs* world, const char* name, byte graybox, byte amount) {
    const entity graph = texture_graph(world, name);
    texture_graph_color(world, graph, "fill", color_white);
    texture_graph_int(world, graph, "seed", 0);
    texture_graph_color(world, graph, "outline", color_black);
    texture_graph_byte(world, graph, "outline_width", 1);
    entity last = 0;
    const entity fill = texture_graph_node(world, graph, &last, zox_id(FillNode));
    if (graybox) {
        texture_node_color(world, fill, zox_id(PinColor), texture_graybox_color);
    } else {
        texture_node_wire(world, graph, fill, zox_id(PinColor), "fill");
    }
    const entity vary = texture_graph_node(world, graph, &last, zox_id(VaryNode));
    const entity amount_input = spawn_node_input(world, vary, zox_id(PinAmount), 0, 0);
    zox_setv(amount_input, ByteValue, amount);
    texture_node_wire(world, graph, vary, zox_id(PinSeed), "seed");
    const entity border = texture_graph_node(world, graph, &last, zox_id(BorderNode));
    texture_node_wire(world, graph, border, zox_id(PinColor), "outline");
    texture_node_wire(world, graph, border, zox_id(PinWidth), "outline_width");
    texture_graph_node(world, graph, &last, zox_id(TextureOutputNode));
    return graph;
}

// a texture graph's preview (add_node_preview, the editor's graph view): a texture of its own drawn by it, each step a
//  snapshot (StackSnapshots); 0 for another graph
#define texture_preview_size 32
entity spawn_texture_preview(ecs* world, entity graph, entity holder, lint seed) {
    if (!zox_valid(graph) || !zox_has(graph, TextureGraph)) {
        return 0;
    }
    const entity e = spawn_texture(world, prefab_texture, int2_single(texture_preview_size));
    zox_setv(e, Seed, seed);
    zox_add(e, TextureGraphPreview);
    zox_add(e, StackSnapshots);
    set_texture_graph(world, e, graph);
    if (holder) {
        zox_set_parent_non_fragment(world, e, holder);
    }
    return e;
}

void spawn_texture_graphs(ecs* world) {
    add_node_preview(spawn_texture_preview);
    add_graph_node_kind("fill", zox_id(TextureGraph), spawn_texture_fill_default);
    add_graph_node_kind("vary", zox_id(TextureGraph), spawn_texture_vary_default);
    add_graph_node_kind("border", zox_id(TextureGraph), spawn_texture_border_default);
    add_graph_node_kind("glow", zox_id(TextureGraph), spawn_texture_glow_default);
    add_graph_node_kind("shade", zox_id(TextureGraph), spawn_texture_shade_default);
    add_graph_node_kind("output", zox_id(TextureGraph), spawn_texture_output_default);
    texture_graph_fill = spawn_texture_graph_fill(world);
    texture_graph_frame = spawn_texture_graph_frame(world);
    texture_graph_icon = spawn_texture_graph_icon(world);
    texture_graph_arrow = spawn_texture_graph_arrow(world);
    texture_graph_plus = spawn_texture_graph_plus(world);
    texture_graph_water = spawn_texture_graph_water(world);
    texture_graph_noise = spawn_texture_graph_vary(world, "texture_noise", 0, texture_noise_amount);
    texture_graph_graybox = spawn_texture_graph_vary(world, "texture_graybox", 1, 0);
}

// blocks' plain textures' outline, width pixels wide (0 none): the ones made drawn again, then the tilemaps they're on
void set_block_texture_outline(ecs* world, byte width) {
    zox_setv(find_node_variable(world, texture_graph_noise, "outline_width"), ByteValue, width);
    entity_array_d* textures = zox_linked_collect(world, NodeGraphLink, texture_graph_noise);
    for (size_t i = 0; i < textures->size; i++) {
        texture_generate(world, textures->data[i]);
    }
    dispose_entity_array_d(textures);
    entity_array_d* tilemaps = zox_each_collect(world, zox_id(Tilemap));
    for (size_t i = 0; i < tilemaps->size; i++) {
        if (zox_has(tilemaps->data[i], TilemapSize)) {
            generate_begin(world, tilemaps->data[i], zox_id(GenerateTilemap));
        }
    }
    dispose_entity_array_d(tilemaps);
}
