// a repeat node (a stacked graph's, 2026-12-22): its target's step run count times, then its chain goes on
//  - in: the previous node's NodeLink
//  - PinA "count": how many times (ByteValue, its own or wired to a graph variable)
//  - PinB "target": the node it runs (ValueLink), off its chain, its child
//  - out: its NodeLink, the next node
//  - run by its module's runner (models' model_step, textures' texture_step) calling node_repeat_target
entity spawn_node_repeat(ecs* world, byte count, entity target) {
    zox_instance(prefab_node);
    zox_name("node_repeat");
    zox_add(e, NodeRepeat);
    set_ZoxName(world, e, "repeat");
    const entity times = spawn_node_input_named(world, e, zox_id(PinA), "count", 0, 0); // a local: zox_setv uses it more than once
    zox_setv(times, ByteValue, count);
    spawn_node_input_named(world, e, zox_id(PinB), "target", 0, target);
    if (target) {
        zox_set_parent_non_fragment(world, target, e);
    }
    return e;
}

// the graph editor's create menu: hook its target with the "target" input
entity spawn_node_repeat_default(ecs* world) {
    return spawn_node_repeat(world, 2, 0);
}

// run's step, a repeat: its target's step into target, its count (0 with no target)
byte node_repeat_target(const StackRun* run, StackStep* target) {
    ecs* world = run->world;
    const entity node = stack_input_link(run, zox_id(PinB));
    if (!zox_valid(node)) {
        zox_loge("[repeat] [%s] has no target", zox_getn(run->step->node));
        return 0;
    }
    graph_stack_step(world, run->stack, node, target);
    const byte* count = stack_input(run, zox_id(PinA), zox_id(ByteValue));
    return count ? *count : 1;
}
