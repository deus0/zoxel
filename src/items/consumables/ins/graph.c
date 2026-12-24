// item graphs (2026-12-22): a graph that makes an item, its stack run all at once as it's called (a realm's items are
//  there as its step makes them, no process), each node a step whose output pin writes a graph variable the next
//  node's input reads
//  - spawn vox: PinA "blueprint" (a model graph) run on a new model of the run's seed at PinB "depth", out PinA "model"
//  - bake: PinA "model" baked from the front at PinB "icon" (a depth), out PinA "texture", its icon (waits on the model)
//  - spawn item: the item of PinA "model" and PinB "texture", out PinA "item"
//  - consumable: PinA "item" eaten to restore PinB "stat" by PinC "value", its times its own (WarmupTime..)
//  - a run's own values (StackRun values, by its variables' places): the caller's "depth", "icon", "value", "blueprint" and "stat"
//    (.e) by name, then what its nodes write by their outputs' variables, "model", "texture", "item" (.e)
//  - the graph is built once at boot (one built in a system has no pins to read till its merge), never written
entity item_graph_consumable;

// node's output role written: its run's own value of the variable the output's wired to
static void item_graph_output(ecs* world, const StackRun* s, entity role, StackSlot* slots, entity value) {
    const entity pin = find_node_pin(world, s->step->node, zox_id(NodeOutput), role);
    const entity variable = pin ? zox_get_link(world, pin, VariableLink) : 0;
    if (!stack_slot_set(s->stack, slots, variable, (StackData) { .e = value })) {
        zox_loge("[item_graph] [%s]'s output isn't wired to a variable", zox_getn(s->step->node));
    }
}

static byte item_graph_byte(const StackRun* s, entity role) {
    const byte* value = stack_input(s, role, zox_id(ByteValue));
    return value ? *value : 0;
}

// graph run for realm: its item (named name, its model from seed), 0 if it made none
entity item_graph_run(ecs* world, entity graph, entity realm, const char* name, lint seed, const StackValue* inputs,
    int inputs_count)
{
    const GraphStack* stack = graph_stack(world, graph);
    StackSlot slots[node_stack_variables];
    const int count = stack_slots_named(world, stack, slots, inputs, inputs_count);
    entity item = 0;
    for (int i = 0; i < stack->count; i++) {
        const StackRun s = { world, &stack->steps[i], slots, count, 0, stack };
        const entity node = s.step->node;
        if (zox_has(node, ItemSpawnVoxNode)) {
            const entity blueprint = stack_input_link(&s, zox_id(PinA));
            if (!zox_valid(blueprint)) {
                zox_loge("[item_graph] [%s] has no blueprint", name);
                return 0;
            }
            const entity model = spawn_blueprint_models(world, realm, blueprint, seed, name,
                item_graph_byte(&s, zox_id(PinB)), 1).y;
            item_graph_output(world, &s, zox_id(PinA), slots, model);
        } else if (zox_has(node, ItemBakeNode)) {
            const entity model = stack_input_link(&s, zox_id(PinA));
            const byte2 size = byte2_single(octree_size(item_graph_byte(&s, zox_id(PinB))));
            const entity texture = spawn_texture_from_vox(world, model, size, direction_front);
            zox_set_parent(world, texture, realm);
            item_graph_output(world, &s, zox_id(PinA), slots, texture);
        } else if (zox_has(node, ItemSpawnNode)) {
            const entity model = stack_input_link(&s, zox_id(PinA));
            const entity texture = stack_input_link(&s, zox_id(PinB));
            if (!zox_valid(model) || !zox_valid(texture)) {
                zox_loge("[item_graph] [%s] has no model or texture", name);
                return 0;
            }
            item = spawn_item_of(world, realm, name, model, texture);
            item_graph_output(world, &s, zox_id(PinA), slots, item);
        } else if (zox_has(node, ItemConsumableNode)) {
            const float* value = stack_input(&s, zox_id(PinC), zox_id(FloatValue));
            set_item_consumable(world, stack_input_link(&s, zox_id(PinA)),
                stack_input_link(&s, zox_id(PinB)), value ? *value : 0,
                zox_getv(node, WarmupTime), zox_getv(node, CooldownTime), zox_getv(node, SwingTime));
        }
    }
    return item;
}

// graph's node of kind (named name for the editor) after last
static entity item_graph_node(ecs* world, entity last, entity kind, const char* name) {
    const entity e = spawn_node_leaf(world, prefab_node);
    zox_add_id(e, kind);
    set_ZoxName(world, e, name);
    new_link_single_node(world, last, e);
    return e;
}

// node's output role, named name, wired to variable: its runs write their own value of it
static void item_graph_node_output(ecs* world, entity node, entity role, const char* name, entity variable) {
    const entity pin = spawn_node_output(world, node, role);
    set_ZoxName(world, pin, name);
    zox_link(world, pin, VariableLink, variable);
}

// spawn vox, bake, spawn item, consumable: food (a cookie), eaten at its swing's first bite (no cast), to the mouth
//  and bites
entity spawn_item_graph_consumable(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "item consumable");
    zox_add(graph, GraphStack);
    const entity blueprint = spawn_node_variable(world, graph, "blueprint");
    const entity stat = spawn_node_variable(world, graph, "stat");
    const entity depth = spawn_node_variable(world, graph, "depth");
    zox_setv(depth, ByteValue, nodegraph_max_depth);
    const entity icon = spawn_node_variable(world, graph, "icon");
    zox_setv(icon, ByteValue, small_model_icon_depth(nodegraph_max_depth));
    const entity value = spawn_node_variable(world, graph, "value");
    zox_setv(value, FloatValue, 0);
    const entity model = spawn_node_variable(world, graph, "model");
    const entity texture = spawn_node_variable(world, graph, "texture");
    const entity item = spawn_node_variable(world, graph, "item");
    const entity vox = item_graph_node(world, graph, zox_id(ItemSpawnVoxNode), "spawn vox");
    spawn_node_input_named(world, vox, zox_id(PinA), "blueprint", blueprint, 0);
    spawn_node_input_named(world, vox, zox_id(PinB), "depth", depth, 0);
    item_graph_node_output(world, vox, zox_id(PinA), "model", model);
    const entity bake = item_graph_node(world, vox, zox_id(ItemBakeNode), "bake texture");
    spawn_node_input_named(world, bake, zox_id(PinA), "model", model, 0);
    spawn_node_input_named(world, bake, zox_id(PinB), "icon", icon, 0);
    item_graph_node_output(world, bake, zox_id(PinA), "texture", texture);
    const entity spawn = item_graph_node(world, bake, zox_id(ItemSpawnNode), "spawn item");
    spawn_node_input_named(world, spawn, zox_id(PinA), "model", model, 0);
    spawn_node_input_named(world, spawn, zox_id(PinB), "texture", texture, 0);
    item_graph_node_output(world, spawn, zox_id(PinA), "item", item);
    const entity consumable = item_graph_node(world, spawn, zox_id(ItemConsumableNode), "consumable");
    spawn_node_input_named(world, consumable, zox_id(PinA), "item", item, 0);
    spawn_node_input_named(world, consumable, zox_id(PinB), "stat", stat, 0);
    spawn_node_input_named(world, consumable, zox_id(PinC), "value", value, 0);
    zox_setv(consumable, WarmupTime, 0);
    zox_setv(consumable, CooldownTime, 1);
    zox_setv(consumable, SwingTime, 1);
    return graph;
}

void spawn_item_graphs(ecs* world) {
    item_graph_consumable = spawn_item_graph_consumable(world);
}
