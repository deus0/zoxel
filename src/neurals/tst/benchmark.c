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

typedef enum {
    neural_fixture_feed_forward,
    neural_fixture_recurrent,
    neural_fixture_modulated,
} neural_fixture_mode;

static entity neural_test_brain(ecs* world, byte hybrid, neural_fixture_mode mode) {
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
    const neural_memory memory[] = { { 7, 0.5f, 0.01f }, { 16, 0.75f, 0.02f } };
    const byte recurrent = mode != neural_fixture_feed_forward;
    if (recurrent) {
        edges[1].source = neural_delayed_bit | 7;
        edges[19].source = neural_delayed_bit | 12;
        edges[37].source = neural_delayed_bit | 19;
    }
    const neural_modulator mods[] = {
        { 7, neural_mod_cluster_bit | 4, -0.25f, neural_mod_activity },
        { 2, 8, 0.25f, neural_mod_sensitivity },
        { 12, neural_mod_cluster_bit | 12, 0.25f, neural_mod_rate },
        { 12, 16, 0.25f, neural_mod_persistence },
        { 19, 20, -0.25f, neural_mod_excitation },
    };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 4, ends, neural_test_nodes, edges, edge,
        memory, recurrent ? 2 : 0, mods, mode == neural_fixture_modulated ? 5 : 0);
    if (brain) {
        const ordered_children children = zox_get_ordered_children(world, brain);
        for (int i = 0; i < neural_test_inputs; i++) {
            const entity e = children.value[i];
            zox_setv(e, Signal, i * 0.25f);
        }
    }
    return brain;
}

// Train one of the three incoming edges on each non-input neuron.
static entity neural_test_training_brain(ecs* world, neural_fixture_mode mode) {
    const entity brain = neural_test_brain(world, 1, mode);
    if (!brain) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const int outputs[] = { 0, 3 };
    const int cluster[] = { 0, 3, 6, 9, 12, 15, 18, 21 };
    if (!neural_enable_plasticity(world, brain, outputs, 2) ||
        !neural_enable_plasticity(world, children.value[4], cluster, 8) ||
        !neural_enable_plasticity(world, children.value[5], cluster, 8) ||
        !neural_set_learning_rate(world, brain, 0.01f) ||
        !neural_set_learning_rate(world, children.value[4], 0.005f) ||
        !neural_set_trace_decay(world, brain, 0.8f)) {
        zox_delete(brain);
        return 0;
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
            brains[i] = neural_test_training_brain(world, neural_fixture_modulated);
            if (!brains[i]) {
                zox_tst_check(0, "cleanup fixture failed to spawn");
                return;
            }
            const ordered_children cluster_children = zox_get_ordered_children(world, brains[i]);
            if ((i && !neural_share_topology(world, brains[i], brains[0])) ||
                !neural_schedule_cluster(world, cluster_children.value[4], neural_test_policy) ||
                !neural_schedule_cluster(world, cluster_children.value[5], neural_test_policy)) {
                zox_tst_check(0, "cleanup could not configure scheduling");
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
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralMemory* memory = zox_get(brain, NeuralMemory);
    if (previous) {
        bytes += sizeof(*previous) + previous->length * sizeof(neural_previous);
    }
    if (memory) {
        bytes += sizeof(*memory) + memory->length * sizeof(neural_memory);
    }
    const NeuralModulators* mods = zox_get(brain, NeuralModulators);
    if (mods) {
        bytes += sizeof(*mods) + mods->length * sizeof(neural_modulator);
    }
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

static void neural_benchmark_sweep(ecs* world, const entity* brains, int count, const char* layout, lint heap) {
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
        layout, count, neural_test_nodes, neural_test_edges, payload,
        (long long) heap, neural_test_has_heap ? "glibc" : "unavailable", ms / rounds, ms * 1000 / (rounds * count));
}

static int neural_test_credit_bytes(ecs* world, entity owner) {
    const NeuralTraces* traces = zox_get(owner, NeuralTraces);
    int bytes = traces ? sizeof(*traces) + traces->length * sizeof(neural_trace) : 0;
    if (zox_has(owner, NeuralLearningRate)) {
        bytes += sizeof(NeuralLearningRate);
    }
    return bytes;
}

static double neural_learning_clock_ms(void) {
#if defined(zox_linux) && defined(CLOCK_THREAD_CPUTIME_ID)
    struct timespec ts;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) == 0) {
        return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
    }
#endif
    return get_time_ms();
}

static void neural_learning_sweep(ecs* world, const entity* brains, int count, lint heap, byte learn) {
    enum { rounds = 100 };
    uint seed = 6471;
    byte valid = 1;
    const lint before = zox_allocation_count();
    const double start = neural_learning_clock_ms();
    for (int round = 0; round < rounds; round++) {
        for (int i = 0; i < count; i++) {
            float probabilities[2];
            if (!neural_action_probabilities(world, brains[i], probabilities, 2)) {
                valid = 0;
                continue;
            }
            const int action = neural_sample_action(probabilities, 2, &seed);
            valid &= action >= 0;
            if (learn) {
                valid &= neural_record_action(world, brains[i], probabilities, 2, action);
                neural_apply_reward(world, brains[i], action ? 0.05f : -0.05f);
            }
        }
    }
    const double elapsed = neural_learning_clock_ms() - start;
    zox_tst_check(valid && zox_allocation_count() == before, "decisions or learning failed or allocated");
    const entity brain = brains[0];
    const NeuralGradients* gradients = zox_get(brain, NeuralGradients);
    int bytes = sizeof(*gradients) + gradients->length * sizeof(float) + sizeof(NeuralTraceDecay) +
        neural_test_credit_bytes(world, brain);
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        bytes += neural_test_credit_bytes(world, children.value[i]);
    }
    zox_log("[tst] learning benchmark %s %i brains, %i graph + %i learning bytes/brain, "
        "heap delta %lld bytes (%s), %.3f ms/sweep",
        learn ? "decide+learn" : "decide", count, neural_test_graph_bytes(world, brain), bytes, (long long) heap,
        neural_test_has_heap ? "glibc" : "unavailable", elapsed / rounds);
}

static void neural_benchmark_check(ecs* world, byte hybrid, byte learning, neural_fixture_mode mode) {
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
            brains[spawned] = learning ? neural_test_training_brain(world, mode)
                : neural_test_brain(world, hybrid, mode);
            if (!brains[spawned]) {
                break;
            }
        }
        zox_tst_check(spawned == sizes[s], "benchmark fixture failed to spawn");
        if (spawned != sizes[s]) {
            break;
        }
        const lint heap = neural_test_heap() - before;
        if (learning) {
            neural_learning_sweep(world, brains, spawned, heap, 0);
            neural_learning_sweep(world, brains, spawned, heap, 1);
        } else {
            const char* layout = mode == neural_fixture_modulated ? "modulated" :
                mode == neural_fixture_recurrent ? "recurrent" : hybrid ? "hybrid" : "individual";
            neural_benchmark_sweep(world, brains, spawned, layout, heap);
        }
    }
    for (int i = 0; i < spawned; i++) {
        zox_delete(brains[i]);
    }
    zox_free(brains);
}

static void neural_benchmark_hybrid(ecs* world) {
    neural_benchmark_check(world, 1, 0, neural_fixture_feed_forward);
}

static void neural_benchmark_individual(ecs* world) {
    neural_benchmark_check(world, 0, 0, neural_fixture_feed_forward);
}

static void neural_benchmark_learning(ecs* world) {
    neural_benchmark_check(world, 1, 1, neural_fixture_feed_forward);
}

static void neural_benchmark_recurrent(ecs* world) {
    neural_benchmark_check(world, 1, 0, neural_fixture_recurrent);
}

static void neural_benchmark_regulation_control(ecs* world) {
    neural_benchmark_check(world, 1, 1, neural_fixture_recurrent);
}

static void neural_benchmark_modulation(ecs* world) {
    neural_benchmark_check(world, 1, 1, neural_fixture_modulated);
}
