// texture graphs run by their stacks (nodes/fun/stack.c): a queued texture's every node at once, in order, each a
//  step drawing on its pixels with its inputs (its graph's, its texture's own values: ins/graph.c texture_stack_values)
// seconds a frame drawing them, the rest wait for the next; debug builds (-O0) draw many times slower (a text's
//  new glyphs drawn within a few frames: tst text_order)
#ifdef zox_debug
#define texture_stack_budget 0.03
#else
#define texture_stack_budget 0.002
#endif

color texture_input_color(const StackRun* run, entity role, color fallback) {
    const color* value = stack_input(run, role, zox_id(ColorValue));
    return value ? *value : fallback;
}

int texture_input_byte(const StackRun* run, entity role, int fallback) {
    const byte* value = stack_input(run, role, zox_id(ByteValue));
    return value ? *value : fallback;
}

int texture_input_int(const StackRun* run, entity role, int fallback) {
    const int* value = stack_input(run, role, zox_id(IntValue));
    return value ? *value : fallback;
}

float texture_input_float(const StackRun* run, entity role, float fallback) {
    const float* value = stack_input(run, role, zox_id(FloatValue));
    return value ? *value : fallback;
}

// a step's region: its "shape" (none: the whole texture) cut by "corner" pixels, from "inset" deep, "width" deep (all
//  of it if it has none); its depth to free
static TextureRegion texture_step_region(const StackRun* run, int2 size) {
    ecs* world = run->world;
    TextureRegion region = { size, malloc(sizeof(int) * size.x * size.y),
        texture_input_byte(run, zox_id(PinInset), 0),
        // An absent width fills the whole region, even on a large window.
        texture_input_byte(run, zox_id(PinWidth), int_max(size.x, size.y) + 1) };
    const entity shape = stack_input_link(run, zox_id(PinShape));
    const int corner = texture_input_byte(run, zox_id(PinCorner), 0);
    if (shape) {
        shape2_depth(world, shape, size, corner, region.depth);
    } else {
        shape2_depth_whole(size, corner, region.depth);
    }
    return region;
}

// a module's own texture node (glyphs' GlyphNode): its tag and its step (add_texture_step)
typedef void (*texture_step_draw)(const StackRun* run, entity e, TextureData* data, int2 size);
#define texture_step_kinds_max 8
struct { entity tag; texture_step_draw draw; } texture_step_kinds[texture_step_kinds_max];
byte texture_step_kinds_count = 0;

void add_texture_step(entity tag, texture_step_draw draw) {
    if (texture_step_kinds_count < texture_step_kinds_max) {
        texture_step_kinds[texture_step_kinds_count].tag = tag;
        texture_step_kinds[texture_step_kinds_count++].draw = draw;
    }
}

// e's model's picture's depths, NULL if none are baked at its size (a texture of no model)
static const byte* texture_depths(ecs* world, entity e, int2 size) {
    const TextureDepth* depths = zox_get(e, TextureDepth);
    return depths && depths->length == size.x * size.y ? depths->value : NULL;
}

// one node's step on e's pixels (data, made its size by the stack)
static byte texture_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    ecs* world = run->world;
    const entity node = run->step->node;
    byte handled = 1;
    if (zox_has(node, NodeRepeat)) {   // its target its count times (nodes' node_repeat_target)
        StackStep target;
        const byte count = node_repeat_target(run, &target);
        StackRun round = *run;
        round.step = &target;
        for (byte i = 0; i < count; i++) {
            handled &= texture_step(&round, e, data, size);
        }
        return handled;
    }
    if (zox_has(node, FillNode)) {
        generate_texture_fill(data->value, size, texture_input_color(run, zox_id(PinColor), color_white));
    } else if (zox_has(node, FillShape2Node) || zox_has(node, BevelNode) || zox_has(node, NoiseNode) ||
        zox_has(node, BorderNode) || zox_has(node, GradientNode))
    {
        TextureRegion region = texture_step_region(run, size);
        if (zox_has(node, FillShape2Node)) {
            draw_texture_fill_region(data->value, &region, texture_input_color(run, zox_id(PinColor), color_white));
        } else if (zox_has(node, GradientNode)) {
            draw_texture_gradient(data->value, &region, texture_input_float(run, zox_id(PinGradient), 0));
        } else if (zox_has(node, BevelNode)) {
            draw_texture_bevel(data->value, &region, texture_input_float(run, zox_id(PinLight), 1.25f),
                texture_input_float(run, zox_id(PinDark), 0.75f));
        } else if (zox_has(node, BorderNode)) {
            draw_texture_border(data->value, &region, texture_input_color(run, zox_id(PinColor), color_black));
        } else {
            draw_texture_noise(data->value, &region, texture_input_byte(run, zox_id(PinAmount), 0),
                texture_input_int(run, zox_id(PinSeed), 0));
        }
        free(region.depth);
    } else if (zox_has(node, GlowNode)) {
        draw_texture_glow(data->value, size, texture_input_color(run, zox_id(PinColor), color_clear),
            texture_input_float(run, zox_id(PinRadius), 1));
    } else if (zox_has(node, ShadeNode)) {
        const byte* depths = texture_depths(world, e, size);
        if (depths) {
            draw_texture_shade(data->value, depths, size, texture_input_float(run, zox_id(PinLight), 0),
                texture_input_float(run, zox_id(PinDark), 0), texture_input_float(run, zox_id(PinRim), 0));
        }
    } else if (zox_has(node, OutlineNode) && !stack_input_source(run, zox_id(PinFill)) && texture_depths(world, e, size)) {
        draw_texture_outline_depth(data->value, texture_depths(world, e, size), size,
            texture_input_color(run, zox_id(PinColor), color_black), texture_input_byte(run, zox_id(PinThickness), 1));
    } else if (zox_has(node, OutlineNode)) {
        draw_texture_outline(data->value, size, texture_input_color(run, zox_id(PinFill), color_white),
            texture_input_color(run, zox_id(PinColor), color_black), texture_input_byte(run, zox_id(PinThickness), 1));
    } else if (zox_has(node, VaryNode)) {
        draw_texture_vary(data->value, size, texture_input_byte(run, zox_id(PinAmount), 0),
            texture_input_int(run, zox_id(PinSeed), 0));
    } else if (zox_has(node, WaterNode) && zox_has(e, TextureFrames)) {
        // its frames, the first shown (texture_animate_system plays them)
        TextureFrames* frames = zox_getm(e, TextureFrames);
        const int length = size.x * size.y;
        resize_TextureFrames(frames, length * zox_water_frames);
        generate_texture_water(frames->value, size, zox_water_frames, texture_input_color(run, zox_id(PinColor), color_white),
            texture_input_int(run, zox_id(PinSeed), 0));
        memcpy(data->value, frames->value, length * sizeof(color));
    } else {
        handled = zox_has(node, TextureOutputNode);
    }
    for (byte i = 0; i < texture_step_kinds_count; i++) {
        if (zox_has_id(node, texture_step_kinds[i].tag)) {
            texture_step_kinds[i].draw(run, e, data, size);
            handled = 1;
        }
    }
    return handled;
}

// a preview's step (StackSnapshots): its pixels as node left them, a child of e, its own icon (TextureLink)
static void texture_snapshot(ecs* world, entity e, entity node, const TextureData* data, int2 size) {
    const entity snapshot = spawn_node_snapshot(world, e, node);
    zox_set_ptr(snapshot, TextureData, *data);  // copied (its copy hook): the texture goes on changing
    zox_set(snapshot, TextureSize, { size });
    zox_link(world, snapshot, TextureLink, snapshot);
}

// e drawn by graph's stack, its own values from it
byte texture_stack_run_values(ecs* world, entity e, entity graph, TextureData* data, int2 size,
    const StackValue* values, int count)
{
    const GraphStack* stack = graph_stack(world, graph);
    StackSlot slots[node_stack_variables];
    const int slots_count = stack_slots_named(world, stack, slots, values, count);
    StackRun run = { world, NULL, slots, slots_count, 0, stack };
    const byte snapshots = zox_has(e, StackSnapshots);
    byte handled = 1;
    resize_TextureData(data, size.x * size.y);
    for (int i = 0; i < stack->count; i++) {
        run.step = &stack->steps[i];
        handled &= texture_step(&run, e, data, size);
        if (snapshots) {
            texture_snapshot(world, e, run.step->node, data, size);
        }
    }
    return handled;
}

void texture_stack_run(ecs* world, entity e, entity graph, TextureData* data, int2 size) {
    if (zox_has(e, TextureGraphPreview)) {
        const StackValue seed = { "seed", { .i = (int) zox_getv(e, Seed) } };
        texture_stack_run_values(world, e, graph, data, size, &seed, 1);
        return;
    }
    StackValue values[texture_stack_values_max];
    const int count = texture_stack_values(world, e, values);
    texture_stack_run_values(world, e, graph, data, size, values, count);
}

// this frame's drawing past its budget (texture_stack_budget)
static byte texture_stack_over() {
    static double frame = -1, began = 0;
    return stack_budget_over(texture_stack_budget, &frame, &began);
}

// textures to generate (core Generate) drawn by their graphs' stacks, uploaded; past the frame's budget they keep it,
//  drawn in the next frames'
//  - it runs before every system that changes a texture (zoxp_begin): one added again in the merge that removes it
//    stays, else its newest colours are never drawn (a restyle by a timed event, tst texture_stack_budget)
void texture_stack_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TextureSize);
    zox_sys_out(TextureData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TextureSize, size);
        zox_sys_o(TextureData, data);
        const entity graph = zox_get_link(world, e, NodeGraphLink);
        if (!zox_valid(graph) || !zox_has(graph, NodeGraphStacked)) {
            continue;
        }
        if (!zox_has(graph, GraphStack)) {
            zox_add(graph, GraphStack);     // a loaded graph's (not saved)
            continue;
        }
        // a model's icon: it waits for its model, its graph still running over frames
        const entity model = zox_get_link(world, e, ModelLink);
        if (zox_valid(model) && zox_has(model, Generating)) {
            continue;
        }
        if (texture_stack_over()) {
            continue;
        }
        texture_stack_run(world, e, graph, data, size->value);
        zox_remove(e, Generate);
        zox_add(e, TextureDirty);
    }
    zox_sys_on_end();
} zoxd_system(texture_stack_system);
