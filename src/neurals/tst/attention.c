enum {
    neural_attention_width = 32,
    neural_attention_nodes = 2 * neural_attention_width + 6,
    neural_attention_edges = 6 * neural_attention_width + 2,
};

static entity neural_attention_fixture(ecs* world, byte adaptive) {
    const neural_group groups[] = {
        { 4, neural_input }, { neural_attention_width, neural_cluster },
        { neural_attention_width, neural_cluster }, { 2, neural_output },
    };
    const uint first = 4, second = first + neural_attention_width;
    const uint left = second + neural_attention_width - 1;
    const neural_modulator mods[] = {
        { 0, neural_mod_cluster_bit | first, -1, neural_mod_attention },
        { 0, neural_mod_cluster_bit | second, 1, neural_mod_attention },
        { 0, left + 1, -1, neural_mod_activity },
        { 0, left + 2, 1, neural_mod_activity },
    };
    neural_connection edges[neural_attention_edges];
    int ends[neural_attention_nodes] = { 0 };
    int count = 0;
    for (uint id = first; id <= left; id++) {
        edges[count++] = (neural_connection) { 1, 1 };
        edges[count++] = (neural_connection) { 2, 0.5f };
        edges[count++] = (neural_connection) { 3, 0.5f };
        ends[id] = count;
    }
    edges[count++] = (neural_connection) { second - 1, 4 };
    ends[left + 1] = count;
    edges[count++] = (neural_connection) { left, 4 };
    ends[left + 2] = count;
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 4, ends, neural_attention_nodes,
        edges, count, NULL, 0, mods, 4);
    if (!brain) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    zox_setv(children.value[1], Signal, 1);
    zox_setv(children.value[2], Signal, 0.5f);
    zox_setv(children.value[3], Signal, -0.5f);
    neural_cluster_policy policy = neural_test_policy;
    policy.baseline = 0.5f;
    if (adaptive && (!neural_schedule_cluster(world, children.value[4], policy) ||
        !neural_schedule_cluster(world, children.value[5], policy) || !neural_set_schedule_budget(world, brain, 1))) {
        zox_delete(brain);
        return 0;
    }
    return brain;
}

// Count weighted inputs the forward pass skipped. This runs outside timed sweeps.
static int neural_attention_skipped_edges(ecs* world, entity brain) {
    int skipped = 0;
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        const entity cluster = children.value[i];
        const NeuralClusterSchedule* state = zox_get(cluster, NeuralClusterSchedule);
        if (state && !state->evaluated) {
            skipped += zox_get(cluster, NeuralConnections)->length;
        }
    }
    return skipped;
}

static void neural_selective_attention_check(ecs* world) {
    const entity adaptive = neural_attention_fixture(world, 1);
    const entity control = neural_attention_fixture(world, 0);
    zox_tst_check(adaptive && control, "attention experiment fixtures failed to spawn");
    if (!adaptive || !control) {
        return;
    }
    const ordered_children a_children = zox_get_ordered_children(world, adaptive);
    const ordered_children b_children = zox_get_ordered_children(world, control);
    enum { trials = 512 };
    uint sequence = 831, seed_adaptive = 155, seed_control = seed_adaptive;
    int correct_adaptive = 0, correct_control = 0, skipped = 0;
    int expected = 0, switches = 0;
    zox_setv(a_children.value[0], Signal, -1);
    zox_setv(b_children.value[0], Signal, -1);
    byte equal = neural_evaluate(world, adaptive) && neural_evaluate(world, control);
    const lint before = zox_allocation_count();
    for (int i = 0; i < trials; i++) {
        const int next = seed_next_range(&sequence, 0, 2);
        zox_getm(a_children.value[0], Signal)->value = next ? 1 : -1;
        zox_getm(b_children.value[0], Signal)->value = next ? 1 : -1;
        float a[2] = { 0 }, b[2] = { 0 };
        equal &= neural_action_probabilities(world, adaptive, a, 2) &&
            neural_action_probabilities(world, control, b, 2) && a[0] == b[0] && a[1] == b[1];
        correct_adaptive += neural_sample_action(a, 2, &seed_adaptive) == expected;
        correct_control += neural_sample_action(b, 2, &seed_control) == expected;
        skipped += neural_attention_skipped_edges(world, adaptive);
        switches += next != expected;
        expected = next;
    }
    const lint allocated = zox_allocation_count() - before;
    zox_log("[tst] selective attention: adaptive %i/%i, always-active %i/%i, %i cue switches, %i/%i weighted inputs skipped",
        correct_adaptive, trials, correct_control, trials, switches, skipped, trials * neural_attention_edges);
    zox_tst_check(equal && correct_adaptive == correct_control && correct_control >= 490 && switches > 200 &&
        skipped == trials * 3 * neural_attention_width && !allocated, "selective attention changed decisions or missed work savings");
    zox_tst_check(neural_attention_skipped_edges(world, control) == 0 && !zox_has(control, NeuralSchedule),
        "always-active fixture used adaptive scheduling");
}

typedef struct {
    entity brain;
    entity cue;
} neural_attention_sample;

static byte neural_attention_sweep(ecs* world, const neural_attention_sample* brains, int count, float cue) {
    byte valid = 1;
    for (int i = 0; i < count; i++) {
        zox_getm(brains[i].cue, Signal)->value = cue;
        valid &= neural_evaluate(world, brains[i].brain);
    }
    return valid;
}

static void neural_attention_benchmark_check(ecs* world, byte adaptive) {
    enum { limit = 10000, sweeps = 100 };
    const int sizes[] = { 1000, limit };
    neural_attention_sample* brains = zox_malloc(limit * sizeof(*brains));
    if (!brains) {
        zox_tst_check(0, "could not allocate attention benchmark cohort");
        return;
    }
    const lint baseline = neural_test_heap();
    int count = 0;
    for (int s = 0; s < 2; s++) {
        for (; count < sizes[s]; count++) {
            const entity brain = neural_attention_fixture(world, adaptive);
            if (!brain) {
                break;
            }
            const ordered_children children = zox_get_ordered_children(world, brain);
            brains[count] = (neural_attention_sample) { brain, children.value[0] };
        }
        zox_tst_check(count == sizes[s], "attention benchmark fixture failed to spawn");
        if (count != sizes[s]) {
            break;
        }
        const lint heap = neural_test_heap() - baseline;
        byte valid = neural_attention_sweep(world, brains, count, -1);
        const lint before = zox_allocation_count();
        const double start = neural_learning_clock_ms();
        for (int i = 0; i < sweeps; i++) {
            valid &= neural_attention_sweep(world, brains, count, i % 2 ? -1 : 1);
        }
        const double elapsed = neural_learning_clock_ms() - start;
        const lint allocated = zox_allocation_count() - before;
        int skipped = 0;
        for (int i = 0; i < count; i++) {
            skipped += neural_attention_skipped_edges(world, brains[i].brain);
        }
        zox_tst_check(valid && !allocated && skipped == (adaptive ? count * 3 * neural_attention_width : 0),
            "attention benchmark failed its allocation or skipped-edge checks");
        zox_log("[tst] attention benchmark %s %i brains: %lld bytes heap (%s), "
            "%.3f ms/sweep, %i/%i weighted inputs skipped/sweep",
            adaptive ? "adaptive" : "always-active", count, (long long) heap,
            neural_test_has_heap ? "glibc" : "unavailable", elapsed / sweeps, skipped, count * neural_attention_edges);
    }
    for (int i = 0; i < count; i++) {
        zox_delete(brains[i].brain);
    }
    zox_free(brains);
}

static void neural_benchmark_attention(ecs* world) {
    neural_attention_benchmark_check(world, 1);
}

static void neural_benchmark_attention_control(ecs* world) {
    neural_attention_benchmark_check(world, 0);
}
