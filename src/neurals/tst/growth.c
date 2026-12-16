static const neural_growth_limits neural_test_growth_limits = { 16, 32, 32768, 1, 719 };

static void neural_edits_check(ecs* world) {
    const neural_group groups[] = { { 2, neural_input }, { 2, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 0, 1, 2, 3, 3 };
    const neural_connection edges[] = { { 0, 2 }, { neural_delayed_bit | 2, 1 }, { 2, 0.5f } };
    const neural_memory memory[] = { { 2, 0.5f, 0 } };
    const entity brain = spawn_neural_brain_with_memory(world, groups, 3, ends, 6, edges, 3, memory, 1);
    zox_tst_check(brain, "structural fixture failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity input = children.value[0], cluster = children.value[2], output = children.value[3];
    const int plastic[] = { 0 };
    const byte ready = neural_enable_growth(world, brain, neural_test_growth_limits) &&
        neural_schedule_cluster(world, cluster, (neural_cluster_policy) { 1, 0.1f, 0.2f, 0.5f, 1, 2, 0 }) &&
        neural_enable_plasticity(world, brain, plastic, 1) && neural_set_learning_rate(world, brain, 0.25f);
    zox_tst_check(ready, "failed to enable structural editing, scheduling or learning");
    if (!ready) {
        return;
    }
    zox_setv(input, Signal, 1);
    float probabilities[2];
    const byte evaluated = neural_action_probabilities(world, brain, probabilities, 2) &&
        neural_record_action(world, brain, probabilities, 2, 0);
    const float trace = zox_get(brain, NeuralTraces)->value[0].value;
    neural_apply_reward(world, brain, 1);
    const float weight = zox_get(brain, NeuralConnections)->value[0].weight;
    const neural_edit split = { .kind = neural_split_connection, .cluster = cluster, .destination = 4 };
    const byte split_ok = neural_edit_brain(world, brain, split);
    float value = 0;
    zox_tst_check(evaluated && split_ok && zox_getv(output, NeuronId) == 4 &&
        neural_stable_signal(world, brain, 4, &value) && fabsf(value - 1) < 0.000001f &&
        neural_stable_signal(world, brain, 6, &value) && value == 0 &&
        zox_get(brain, NeuralTraces)->value[0].value == trace &&
        zox_get(brain, NeuralConnections)->value[0].weight == weight, "split changed stable IDs, signals, weights or traces");
    zox_tst_check(!neural_edit_brain(world, brain, (neural_edit) { .kind = neural_add_neuron, .cluster = cluster }),
        "growth interval accepted another edit on the same tick");
    zox_setv(input, Signal, 0);
    const lint before = zox_allocation_count();
    const byte learned = neural_action_probabilities(world, brain, probabilities, 2) &&
        neural_stable_signal(world, brain, 3, &value) && value == 2 &&
        fabsf(zox_getv(output, Signal) - weight) < 0.000001f &&
        neural_record_action(world, brain, probabilities, 2, 0);
    neural_apply_reward(world, brain, 1);
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(learned && !allocated && zox_get(brain, NeuralConnections)->value[0].weight > weight,
        "edited graph lost memory, scheduled execution, or allocation-free learning");

    const neural_edit remove = { .kind = neural_remove_neuron, .destination = 6 };
    const neural_edit add = { .kind = neural_add_connection, .destination = 4, .connection = { 2, 3 } };
    const neural_edit cut = { .kind = neural_remove_connection, .destination = 4 };
    zox_tst_check(neural_edit_brain(world, brain, remove) && !neural_stable_signal(world, brain, 6, &value) &&
        neural_edit_brain(world, brain, add) && !neural_edit_brain(world, brain, add) &&
        neural_evaluate(world, brain) && zox_getv(output, Signal) == 1.5f &&
        neural_edit_brain(world, brain, cut) && neural_evaluate(world, brain) && zox_getv(output, Signal) == 0,
        "cluster removal or individual connection editing failed");
    const uint next = zox_get(brain, NeuralGrowth)->next_id;
    zox_tst_check(neural_edit_brain(world, brain, (neural_edit) { .kind = neural_add_neuron, .cluster = cluster }) &&
        next == 7 && neural_stable_signal(world, brain, 7, &value) && !neural_stable_signal(world, brain, 6, &value),
        "cluster growth reused a retired ID");
    zox_defer_begin();
    const byte deferred = neural_edit_brain(world, brain,
        (neural_edit) { .kind = neural_remove_neuron, .destination = 7 });
    zox_defer_end();
    zox_tst_check(!deferred && neural_stable_signal(world, brain, 7, &value), "deferred stage accepted a structural edit");
    zox_delete(brain);
    zox_tst_check(!zox_valid(cluster) && !zox_valid(output), "edited brain did not own its children");
}

static void neural_pruning_check(ecs* world) {
    const neural_group groups[] = { { 2, neural_input }, { 2, neural_cluster }, { 1, neural_output } };
    const int ends[] = { 0, 0, 2, 3, 4 };
    const neural_connection edges[] = { { 1, 1 }, { 0, 0 }, { 1, 1 }, { 2, 1 } };
    const neural_modulator mods[] = { { 3, 4, 0.1f, neural_mod_excitation } };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 3, ends, 5, edges, 4, NULL, 0, mods, 1);
    const int plastic[] = { 1 };
    zox_tst_check(brain && neural_enable_growth(world, brain, neural_test_growth_limits), "pruning fixture setup failed");
    if (!brain || !zox_has(brain, NeuralGrowth)) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity cluster = children.value[2];
    zox_tst_check(neural_enable_plasticity(world, cluster, plastic, 1), "pruning fixture could not mark its weak edge");
    for (uint id = 0; id <= 4; id++) {
        if (id != 2) {
            zox_tst_check(!neural_edit_brain(world, brain, (neural_edit) { .kind = neural_remove_neuron, .destination = id }),
                "pruning removed essential neuron %u", id);
        }
    }
    zox_setv(children.value[0], Signal, 1);
    zox_setv(children.value[1], Signal, 1);
    float value = 0;
    const byte pruned = neural_evaluate(world, brain) && neural_growth_observe(world, brain, 1);
    zox_tst_check(pruned && neural_connection_count(world, brain) == 3 &&
        neural_edit_brain(world, brain, (neural_edit) { .kind = neural_remove_neuron, .destination = 2 }) &&
        neural_evaluate(world, brain) && neural_stable_signal(world, brain, 3, &value) && value == 1,
        "inactive-edge pruning or regulator-preserving cluster compaction failed");
}

static entity neural_growth_fixture(ecs* world, byte adaptive) {
    const neural_group groups[] = { { 2, neural_input }, { 1, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 0, 1, 2, 3 };
    const neural_connection edges[] = { { 0, 3 }, { 2, -1 }, { 2, 1 } };
    const entity brain = spawn_neural_brain(world, groups, 3, ends, 5, edges, 3);
    if (!brain) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const int plastic[] = { 0 };
    neural_growth_limits limits = neural_test_growth_limits;
    limits.interval = 8;
    limits.connections = 4;
    if (!neural_enable_plasticity(world, children.value[2], plastic, 1) ||
        !neural_set_learning_rate(world, brain, 0.4f) || (adaptive && !neural_enable_growth(world, brain, limits))) {
        zox_delete(brain);
        return 0;
    }
    return brain;
}

static int neural_growth_trials(ecs* world, entity brain, uint seed, int trials, byte changed, byte train) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    int successes = 0;
    uint sampling = seed_stream(seed, 199);
    for (int i = 0; i < trials; i++) {
        const int cue = seed_next_range(&seed, 0, 2);
        zox_getm(children.value[0], Signal)->value = changed ? 0 : cue ? 1 : -1;
        zox_getm(children.value[1], Signal)->value = changed ? cue ? 1 : -1 : 0;
        float probabilities[2];
        if (!neural_action_probabilities(world, brain, probabilities, 2)) {
            return -1;
        }
        const int action = neural_sample_action(probabilities, 2, &sampling);
        const byte success = action == cue;
        successes += success;
        if (train) {
            if (!neural_record_action(world, brain, probabilities, 2, action)) {
                return -1;
            }
            neural_apply_reward(world, brain, success ? 1 : -1);
            neural_growth_observe(world, brain, success);
        }
    }
    return successes;
}

static void neural_growing_policy_check(ecs* world) {
    enum { test = 512, early = 64, late = 448 };
    const entity adaptive = neural_growth_fixture(world, 1), twin = neural_growth_fixture(world, 1);
    const entity fixed = neural_growth_fixture(world, 0);
    zox_tst_check(adaptive && twin && fixed, "changing task fixture failed");
    if (!adaptive || !twin || !fixed) {
        return;
    }
    const int before = neural_growth_trials(world, fixed, 621, test, 0, 0);
    const int changed = neural_growth_trials(world, adaptive, 621, test, 1, 0);
    const int trained = neural_growth_trials(world, adaptive, 442, early, 1, 1);
    const int quick = neural_growth_trials(world, adaptive, 621, test, 1, 0);
    const int more = neural_growth_trials(world, adaptive, 317, late, 1, 1);
    const int final = neural_growth_trials(world, adaptive, 621, test, 1, 0);
    neural_growth_trials(world, fixed, 442, early, 1, 1);
    neural_growth_trials(world, fixed, 317, late, 1, 1);
    const int control = neural_growth_trials(world, fixed, 621, test, 1, 0);
    const int twin_early = neural_growth_trials(world, twin, 442, early, 1, 1);
    const int twin_late = neural_growth_trials(world, twin, 317, late, 1, 1);
    const int twin_final = neural_growth_trials(world, twin, 621, test, 1, 0);
    const int grown = neural_connection_count(world, adaptive);
    const int startup = neural_connection_count(world, fixed);
    zox_log("[tst] changing cue: old %i/%i, switched %i/%i, adaptive at %i/%i training %i/%i and %i/%i, fixed %i/%i; edges %i to %i",
        before, test, changed, test, early, early + late, quick, test, final, test, control, test, startup, grown);
    zox_tst_check(before > 500 && changed == control && quick > 450 && final > 500 &&
        trained == twin_early && more == twin_late && final == twin_final &&
        grown == 4 && startup == 3, "adaptive policy failed to outlearn its fixed topology or diverged from its seed");
}

// Two eligible sources compete for one growth slot. Compare the actual
// edge selection as well as the seeded policy's behavior.
static int neural_seeded_edge(ecs* world, uint seed) {
    const neural_group groups[] = { { 3, neural_input }, { 1, neural_cluster } };
    const int ends[] = { 0, 0, 0, 1 };
    const neural_connection edges[] = { { 0, 1 } };
    const entity brain = spawn_neural_brain(world, groups, 2, ends, 4, edges, 1);
    neural_growth_limits limits = neural_test_growth_limits;
    limits.seed = seed;
    limits.connections = 2;
    if (!brain || !neural_enable_growth(world, brain, limits)) {
        return -1;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    zox_setv(children.value[1], Signal, 1);
    zox_setv(children.value[2], Signal, 1);
    const byte grew = neural_evaluate(world, brain) && !neural_growth_observe(world, brain, 0.25f) &&
        neural_evaluate(world, brain) && neural_growth_observe(world, brain, 0.25f);
    const NeuralConnections* links = zox_get(children.value[3], NeuralConnections);
    const int choice = grew && links->length == 2 ? (int) links->value[1].source : -1;
    zox_delete(brain);
    return choice;
}

static void neural_growth_seed_check(ecs* world) {
    const int choice = neural_seeded_edge(world, 719);
    zox_tst_check((choice == 1 || choice == 2) && choice == neural_seeded_edge(world, 719),
        "identical growth seeds chose different connections");
    byte varied = 0;
    for (uint seed = 720; seed < 728; seed++) {
        const int other = neural_seeded_edge(world, seed);
        varied |= (other == 1 || other == 2) && other != choice;
    }
    zox_tst_check(varied, "growth stream did not choose among both eligible connections");
}

static byte neural_growth_bound_check(ecs* world) {
    const entity brain = neural_growth_fixture(world, 0);
    if (!brain) {
        return 0;
    }
    neural_growth_limits cap = neural_test_growth_limits;
    cap.bytes = neural_edit_budget(world, brain, 5, 3) - 1;
    const byte denied = !neural_enable_growth(world, brain, cap) && !zox_has(brain, NeuralIdentities);
    cap.bytes++;
    const byte enabled = neural_enable_growth(world, brain, cap);
    const entity cluster = zox_get_ordered_children(world, brain).value[2];
    const byte bounded = !neural_edit_brain(world, brain, (neural_edit) { .kind = neural_add_neuron, .cluster = cluster }) &&
        !neural_edit_brain(world, brain, (neural_edit) { .kind = neural_add_connection, .destination = 2, .connection = { 1, 0 } }) &&
        neural_connection_count(world, brain) == 3;
    zox_delete(brain);
    return denied && enabled && bounded;
}

static void neural_growth_cleanup_check(ecs* world) {
    enum { cohort = 48, rounds = 16 };
    entity brains[cohort];
    byte valid = 1;
    for (int i = 0; i < cohort; i++) {
        brains[i] = neural_growth_fixture(world, 1);
        if (!brains[i]) {
            zox_tst_check(0, "growth cleanup fixture failed");
            return;
        }
    }
    lint warm = 0;
    for (int round = 0; round < rounds; round++) {
        for (int i = 0; i < cohort; i++) {
            const entity brain = brains[i];
            const entity cluster = zox_get_ordered_children(world, brain).value[2];
            const uint id = zox_get(brain, NeuralGrowth)->next_id;
            valid &= neural_edit_brain(world, brain, (neural_edit) { .kind = neural_add_neuron, .cluster = cluster }) &&
                neural_edit_brain(world, brain, (neural_edit) { .kind = neural_remove_neuron, .destination = id });
            for (int j = 0; j < 8; j++) {
                valid &= neural_evaluate(world, brain);
            }
            valid &= zox_get(brain, NeuralIdentities)->length == 5 && neural_connection_count(world, brain) == 3;
        }
        if (round == 2) {
            warm = neural_test_heap();
        }
    }
    const lint retained = neural_test_heap() - warm;
    for (int i = 0; i < cohort; i++) {
        const entity cluster = zox_get_ordered_children(world, brains[i]).value[2];
        zox_delete(brains[i]);
        valid &= !zox_valid(cluster);
    }
    zox_log("[tst] repeated neural growth/pruning retained %lld bytes after warm-up", (long long) retained);
    zox_tst_check(valid && (!neural_test_has_heap || retained < 32768),
        "growth/pruning retained graph storage or broke ownership");
    zox_tst_check(neural_growth_bound_check(world), "strict graph memory bound was bypassed");
}

static void neural_growth_benchmark_check(ecs* world, byte adaptive) {
    enum { population = 10000, repeats = 100 };
    const int sizes[] = { 1000, population };
    entity* brains = zox_malloc(population * sizeof(*brains));
    if (!brains) {
        zox_tst_check(0, "growth cohort allocation failed");
        return;
    }
    const lint baseline = neural_test_heap();
    int count = 0;
    for (int s = 0; s < 2; s++) {
        byte ready = 1;
        const double start = neural_learning_clock_ms();
        const int first = count;
        for (; count < sizes[s]; count++) {
            const entity brain = neural_growth_fixture(world, adaptive);
            if (!brain) {
                ready = 0;
                break;
            }
            brains[count] = brain;
            const ordered_children children = zox_get_ordered_children(world, brain);
            zox_setv(children.value[1], Signal, 1);
        }
        const double setup = neural_learning_clock_ms() - start;
        const lint initial_heap = neural_test_heap() - baseline;
        const double edit_start = neural_learning_clock_ms();
        if (adaptive) {
            for (int i = first; i < count; i++) {
                ready &= neural_edit_brain(world, brains[i], (neural_edit) {
                    .kind = neural_add_connection, .destination = 2, .connection = { 1, 1 }, .plastic = 1,
                });
            }
        }
        const double editing = neural_learning_clock_ms() - edit_start;
        const lint final_heap = neural_test_heap() - baseline;
        const lint before = zox_allocation_count();
        const double time = neural_learning_clock_ms();
        for (int round = 0; round < repeats; round++) {
            for (int i = 0; i < count; i++) {
                ready &= neural_evaluate(world, brains[i]);
            }
        }
        const double sweep = (neural_learning_clock_ms() - time) / repeats;
        const lint allocated = zox_allocation_count() - before;
        const int edges = count ? neural_connection_count(world, brains[0]) : 0;
        zox_tst_check(ready && !allocated && count == sizes[s] && edges == (adaptive ? 4 : 3),
            "growth benchmark failed its edit, size or inference checks");
        zox_log("[tst] growth benchmark %s %i brains: %i edges, %lld/%lld bytes heap, "
            "%.3f ms spawn, %.3f us/edit, %.3f ms/sweep",
            adaptive ? "adaptive" : "fixed", count, edges, (long long) initial_heap, (long long) final_heap,
            setup, count > first && adaptive ? editing * 1000 / (count - first) : 0, sweep);
        if (!ready) {
            break;
        }
    }
    for (int i = 0; i < count; i++) {
        zox_delete(brains[i]);
    }
    zox_free(brains);
}

static void neural_benchmark_growth(ecs* world) {
    neural_growth_benchmark_check(world, 1);
}

static void neural_benchmark_growth_control(ecs* world) {
    neural_growth_benchmark_check(world, 0);
}
