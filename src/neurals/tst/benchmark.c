#if defined(__GLIBC__) && !defined(__SANITIZE_ADDRESS__)
#include <malloc.h>
#define neural_test_has_heap 1
static lint neural_test_heap(void) {
    const struct mallinfo2 info = mallinfo2();
    return (lint) info.uordblks + (lint) info.hblkhd;
}
#else
#define neural_test_has_heap 0
static lint neural_test_heap(void) {
    return 0;
}
#endif

enum { neural_test_inputs = 4, neural_test_nodes = 22, neural_test_edges = 54 };

static entity neural_test_brain(ecs* world, byte hybrid) {
    const neural_group groups[] = {
        { neural_test_inputs, neural_input },
        { 8, hybrid ? neural_cluster : neural_individual },
        { 8, hybrid ? neural_cluster : neural_individual },
        { 2, neural_output },
    };
    int ends[neural_test_nodes] = { 0 };
    neural_connection edges[neural_test_edges];
    int edge = 0;
    for (int id = neural_test_inputs; id < neural_test_nodes; id++) {
        edges[edge++] = (neural_connection) { id - 1, 0.5f };
        edges[edge++] = (neural_connection) { id - 4, -0.25f };
        edges[edge++] = (neural_connection) { id % neural_test_inputs, 0.75f };
        ends[id] = edge;
    }
    const entity brain = spawn_neural_brain(world, groups, 4, ends, neural_test_nodes, edges, edge);
    if (brain) {
        const ordered_children children = zox_get_ordered_children(world, brain);
        for (int i = 0; i < neural_test_inputs; i++) {
            const entity e = children.value[i];
            zox_setv(e, Signal, i * 0.25f);
        }
    }
    return brain;
}

static void neural_cleanup_check(ecs* world) {
    enum { count = 256, rounds = 8 };
    entity brains[count];
    lint before = 0;
    lint peak = 0;
    for (int round = 0; round < rounds; round++) {
        for (int i = 0; i < count; i++) {
            brains[i] = neural_test_brain(world, 1);
            if (!brains[i]) {
                zox_tst_check(0, "cleanup fixture failed to spawn");
                return;
            }
        }
        const ordered_children children = zox_get_ordered_children(world, brains[0]);
        const entity input = children.value[0], cluster = children.value[4], output = children.value[7];
        if (round == 1) {
            peak = neural_test_heap() - before;
        }
        for (int i = 0; i < count; i++) {
            zox_delete(brains[i]);
        }
        byte deleted = 1;
        for (int i = 0; i < count; i++) {
            deleted &= !zox_valid(brains[i]);
        }
        zox_tst_check(deleted, "brain survived deletion");
        zox_tst_check(!zox_valid(input) && !zox_valid(cluster) && !zox_valid(output),
            "child survived brain deletion");
        if (round == 0) {
            before = neural_test_heap();
        }
    }
    if (neural_test_has_heap) {
        // Allow allocator bookkeeping after warm-up. A leaked array at either
        // cluster or brain scope would grow the heap by more than this.
        const lint slack = 32 * 1024;
        const lint growth = neural_test_heap() - before;
        zox_log("[tst] neural cleanup heap growth %lld bytes, live cohort %lld bytes",
            (long long) growth, (long long) peak);
        zox_tst_check(peak > slack && growth < slack, "neural heap retained %lld bytes", (long long) growth);
    }
}

// Include ECS component payload and pointed-to arrays, excluding tags,
// table metadata, allocator overhead and ordered child bookkeeping.
static int neural_test_graph_bytes(ecs* world, entity brain) {
    const NeuralConnections* edges = zox_get(brain, NeuralConnections);
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    int bytes = sizeof(*edges) + sizeof(*signals) +
        edges->length * sizeof(neural_connection) + signals->length * sizeof(float);
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        bytes += sizeof(NeuronId);
        if (zox_has(e, NeuralCluster)) {
            const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
            const NeuralConnections* connections = zox_get(e, NeuralConnections);
            bytes += sizeof(*neurons) + sizeof(*connections) +
                neurons->length * sizeof(int) + connections->length * sizeof(neural_connection);
        } else {
            bytes += sizeof(Signal);
            if (zox_has(e, NeuralIncoming)) {
                bytes += sizeof(NeuralIncoming);
            }
        }
    }
    return bytes;
}

static void neural_benchmark_sweep(ecs* world, const entity* brains, int count, byte hybrid, lint heap) {
    enum { rounds = 100 };
    const int payload = neural_test_graph_bytes(world, brains[0]);
    byte evaluated = 1;
    const double start = get_time_ms();
    const lint allocations = zox_allocation_count();
    for (int round = 0; round < rounds; round++) {
        for (int i = 0; i < count; i++) {
            evaluated &= neural_evaluate(world, brains[i]);
        }
    }
    const lint allocated = zox_allocation_count() - allocations;
    const double ms = get_time_ms() - start;
    zox_tst_check(evaluated && allocated == 0, "benchmark evaluations failed or allocated %lld times",
        (long long) allocated);
    zox_log("[tst] neural benchmark %s %i brains, %i neurons and %i edges each, "
        "%i bytes of graph data/brain, heap delta %lld bytes (%s), %.3f ms/sweep, %.3f us/brain",
        hybrid ? "hybrid" : "individual", count, neural_test_nodes, neural_test_edges, payload,
        (long long) heap, neural_test_has_heap ? "glibc" : "unavailable", ms / rounds, ms * 1000 / (rounds * count));
}

static void neural_benchmark_check(ecs* world, byte hybrid) {
    enum { limit = 10000 };
    const int sizes[] = { 1000, limit };
    entity* brains = zox_malloc(limit * sizeof(*brains));
    if (!brains) {
        zox_tst_check(0, "benchmark cohort allocation failed");
        return;
    }
    const lint before = neural_test_heap();
    int spawned = 0;
    for (int s = 0; s < 2; s++) {
        for (; spawned < sizes[s]; spawned++) {
            brains[spawned] = neural_test_brain(world, hybrid);
            if (!brains[spawned]) {
                break;
            }
        }
        zox_tst_check(spawned == sizes[s], "benchmark fixture failed to spawn");
        if (spawned != sizes[s]) {
            break;
        }
        neural_benchmark_sweep(world, brains, spawned, hybrid, neural_test_heap() - before);
    }
    for (int i = 0; i < spawned; i++) {
        zox_delete(brains[i]);
    }
    zox_free(brains);
}

static void neural_benchmark_hybrid(ecs* world) {
    neural_benchmark_check(world, 1);
}

static void neural_benchmark_individual(ecs* world) {
    neural_benchmark_check(world, 0);
}
