// tst: node_repeat, a repeat node in a stacked graph runs its target (off its chain) count times, then goes on
//  - a graph: repeat (count 3, its target a node off the chain), then a node after; walked as a runner walks it
//    (a step function per kind, node_repeat_target for a repeat): the target 3 times, then the node after
//  - its stack: 2 steps, the target not one of them (it's no step of its own)
//  - its count wired to a graph variable ("rounds", 2): the target 2 times
//  - run: bash bsh/tst.sh node_repeat
#define zox_tst_repeat_max 8

// graph's stack walked as a runner does: each step's node (a repeat's target its count times) into ran
static int zox_tst_repeat_walk(ecs* world, entity graph, entity* ran) {
    const GraphStack* stack = graph_stack(world, graph);
    int count = 0;
    for (int i = 0; i < stack->count; i++) {
        const StackRun run = { world, &stack->steps[i], NULL, 0, 0, stack };
        if (!zox_has(run.step->node, NodeRepeat)) {
            if (count < zox_tst_repeat_max) {
                ran[count++] = run.step->node;
            }
            continue;
        }
        StackStep target;
        const byte rounds = node_repeat_target(&run, &target);
        for (byte j = 0; j < rounds && count < zox_tst_repeat_max; j++) {
            ran[count++] = target.node;
        }
    }
    return count;
}

static void zox_tst_node_repeat_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "tst_repeat");
    zox_add(graph, GraphStack);
    const entity target = spawn_node_leaf(world, prefab_node);
    const entity repeat = spawn_node_repeat(world, 3, target);
    const entity after = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, graph, repeat);
    new_link_single_node(world, repeat, after);
    zox_tst_check(graph_stack(world, graph)->count == 2, "the stack has [%i] steps, not 2 (the target isn't one)",
        graph_stack(world, graph)->count);
    entity ran[zox_tst_repeat_max];
    const int count = zox_tst_repeat_walk(world, graph, ran);
    zox_tst_check(count == 4, "[%i] steps ran, not 4", count);
    for (int i = 0; i < count && i < 4; i++) {
        const entity expected = i < 3 ? target : after;
        zox_tst_check(ran[i] == expected, "step [%i] ran [%s], not [%s]", i, zox_getn(ran[i]), zox_getn(expected));
    }
    // its count a graph variable's
    const entity graph2 = spawn_nodegraph(world, 0, "tst_repeat_rounds");
    zox_add(graph2, GraphStack);
    const entity rounds = spawn_node_variable(world, graph2, "rounds");
    zox_setv(rounds, ByteValue, 2);
    const entity target2 = spawn_node_leaf(world, prefab_node);
    const entity repeat2 = spawn_node_repeat(world, 9, target2);
    new_link_single_node(world, graph2, repeat2);
    wire_node_input(world, repeat2, zox_id(PinA), rounds);
    const int count2 = zox_tst_repeat_walk(world, graph2, ran);
    zox_tst_check(count2 == 2 && ran[0] == target2 && ran[1] == target2, "the variable's count ran [%i] steps, not 2",
        count2);
    zox_delete(graph);
    zox_delete(graph2);
}
