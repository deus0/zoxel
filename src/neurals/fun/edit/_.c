#include "plan.c"
#include "stage.c"
#include "publish.c"
#include "connection.c"

// Apply at a caller-owned synchronization point between evaluation and
// learning cycles. The old graph stays live until staging has succeeded.
byte neural_edit_brain(ecs* world, entity brain, neural_edit action) {
    if (world != zox_world_of(world) || !zox_valid(brain) || !zox_has(brain, NeuralGrowth)) {
        return 0;
    }
    const NeuralGrowth settings = *zox_get(brain, NeuralGrowth);
    const int nodes = zox_get(brain, NeuralSignals)->length;
    const int edges = neural_connection_count(world, brain);
    const int added_nodes = action.kind == neural_add_neuron || action.kind == neural_split_connection;
    const int added_edges = action.kind == neural_add_connection || action.kind == neural_split_connection;
    if ((uint) (nodes + added_nodes) > settings.limits.neurons || (uint) (edges + added_edges) > settings.limits.connections ||
        neural_edit_budget(world, brain, nodes + added_nodes, edges + added_edges) > settings.limits.bytes ||
        (added_nodes && settings.next_id >= neural_delayed_bit) ||
        ((added_nodes || added_edges) && settings.grew &&
            settings.ticks - settings.last_added < settings.limits.interval)) {
        return 0;
    }
    const int local = neural_edit_local(world, brain, action);
    if (local >= 0) {
        if (local && added_edges) {
            NeuralGrowth* growth = zox_getm(brain, NeuralGrowth);
            growth->last_added = growth->ticks;
            growth->grew = 1;
        }
        return local;
    }
    neural_edit_graph graph = { 0 };
    neural_edit_build build = { 0 };
    neural_edit_plan plan;
    entity staged = 0;
    byte committed = 0;
    if (neural_read_edit_graph(world, brain, &graph) && neural_plan_edit(world, brain, &graph, action, &plan)) {
        staged = neural_stage_edit(world, brain, &graph, plan, &build);
        if (staged && neural_stage_traces(world, staged, &graph, build)) {
            NeuralIdentities identities = { 0 };
            initialize_NeuralIdentities(&identities, build.nodes);
            if (identities.length == build.nodes) {
                const NeuralIdentities* old = zox_get(brain, NeuralIdentities);
                for (int i = 0; i < old->length; i++) {
                    if (i != plan.remove) {
                        identities.value[neural_remap_slot(plan, i)] = old->value[i];
                    }
                }
                if (plan.insert >= 0) {
                    identities.value[plan.insert] = (neural_identity) { .id = settings.next_id };
                }
                neural_publish_edit(world, brain, staged, plan);
                NeuralIdentities* live = zox_getm(brain, NeuralIdentities);
                dispose_NeuralIdentities(live);
                live->value = identities.value;
                live->length = identities.length;
                NeuralGrowth* growth = zox_getm(brain, NeuralGrowth);
                growth->next_id += added_nodes;
                if (added_nodes || added_edges) {
                    growth->last_added = growth->ticks;
                    growth->grew = 1;
                }
                committed = 1;
            }
        }
    }
    if (staged) {
        zox_delete(staged);
    }
    neural_free_edit_build(build);
    neural_free_edit_graph(graph);
    return committed;
}
