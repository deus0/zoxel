static void neural_modulation_check(ecs* world) {
    const neural_group groups[] = {
        { 2, neural_input }, { 1, neural_individual }, { 2, neural_cluster }, { 1, neural_output },
    };
    const int ends[] = { 0, 0, 1, 2, 3, 4 };
    const neural_connection edges[] = { { 0, 1 }, { 0, 2 }, { 0, 2 }, { 4, 1 } };
    const neural_modulator mods[] = {
        { 2, neural_mod_cluster_bit | 3, -0.5f, neural_mod_activity },
        { 3, 2, 0.5f, neural_mod_excitation },
        { 3, 4, 0.25f, neural_mod_sensitivity },
        { 1, 2, -0.25f, neural_mod_excitation },
        { 2, neural_mod_cluster_bit | 3, -0.5f, neural_mod_sensitivity },
        { 1, 5, 2, neural_mod_threshold },
    };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 4, ends, 6, edges, 4, NULL, 0, mods, 6);
    const entity twin = spawn_neural_brain_with_modulation(world, groups, 4, ends, 6, edges, 4, NULL, 0, mods, 6);
    zox_tst_check(brain && twin, "modulated hybrid graph failed to spawn");
    if (!brain || !twin) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const float* signals = zox_get(brain, NeuralSignals)->value;
    zox_setv(children.value[0], Signal, 1);
    zox_setv(children.value[1], Signal, 1);
    const lint before = zox_allocation_count();
    const byte first = neural_evaluate(world, brain) && signals[2] == 1 && signals[3] == 2 &&
        signals[4] == 2 && signals[5] == 2;
    zox_getm(children.value[1], Signal)->value = 0;
    const byte second = neural_evaluate(world, brain) && signals[2] == 1.75f && signals[3] == 0.5f &&
        signals[4] == 1 && signals[5] == 0;
    const byte independent = neural_evaluate(world, twin) && zox_get(twin, NeuralSignals)->value[2] == 0 &&
        zox_get(twin, NeuralPrevious)->value[1].value == 0;
    zox_getm(children.value[1], Signal)->value = 1;
    zox_getm(children.value[0], Signal)->value = 8;
    const byte restores = neural_evaluate(world, brain) && signals[5] > 0;
    const byte closed = neural_evaluate(world, brain) && signals[3] == 0 && signals[4] == 0 && signals[5] == 0;
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(first && second && restores && closed, "signed, competing or timed modulation was incorrect");
    zox_tst_check(independent && !allocated, "twin shared modulation or evaluation allocated");
    zox_tst_check(zox_get(brain, NeuralPrevious)->length == 3 &&
        zox_get(brain, NeuralConnections)->value[0].weight == 1, "regulation duplicated state or changed a baseline");

    neural_modulator invalid = { 1, neural_mod_cluster_bit | 4, 1, neural_mod_activity };
    zox_tst_check(!spawn_neural_brain_with_modulation(world, groups, 4, ends, 6, edges, 4, NULL, 0, &invalid, 1),
        "accepted a cluster target that was not the cluster's first ID");
    invalid.target = 0;
    zox_tst_check(!spawn_neural_brain_with_modulation(world, groups, 4, ends, 6, edges, 4, NULL, 0, &invalid, 1),
        "accepted an externally supplied input as a target");
}

static void neural_modulated_memory_check(ecs* world) {
    const neural_group groups[] = { { 2, neural_input }, { 1, neural_individual }, { 2, neural_cluster } };
    const int ends[] = { 0, 0, 1, 2, 3 };
    const neural_connection edges[] = { { 0, 1 }, { 1, 1 }, { 1, 1 } };
    const neural_memory memory[] = { { 2, 1, 0 }, { 3, 0.25f, 0 } };
    const neural_modulator mods[] = {
        { 2, neural_mod_cluster_bit | 3, 0.5f, neural_mod_persistence },
        { 2, 4, 0.25f, neural_mod_persistence },
    };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 3, ends, 5, edges, 3, memory, 2, mods, 2);
    zox_tst_check(brain, "modulated memory graph failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const float* signals = zox_get(brain, NeuralSignals)->value;
    zox_setv(children.value[0], Signal, 1);
    zox_setv(children.value[1], Signal, 4);
    const byte loaded = neural_evaluate(world, brain) && signals[3] == 4 && signals[4] == 4;
    zox_setv(children.value[0], Signal, 0);
    zox_setv(children.value[1], Signal, 0);
    const byte retained = neural_evaluate(world, brain) && signals[3] == 3 && signals[4] == 3 &&
        neural_evaluate(world, brain) && signals[2] == 1 && signals[3] == 2.25f && signals[4] == 2.25f;
    neural_reset_state(world, children.value[2]);
    const byte baseline = neural_evaluate(world, brain) && signals[3] == 0.5625f && signals[4] == 0;
    zox_tst_check(loaded && retained && baseline, "persistent regulator or temporary decay change was incorrect");
    zox_tst_check(zox_get(brain, NeuralPrevious)->length == 3 &&
        zox_get(brain, NeuralMemory)->value[1].persistence == 0.25f, "retention allocation or baseline changed");
}

static void neural_modulated_reward_check(ecs* world) {
    const neural_group groups[] = { { 2, neural_input }, { 1, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 0, 1, 2, 3 };
    const neural_connection edges[] = { { 1, 1 }, { 2, 1 }, { 2, 0 } };
    const neural_modulator mods[] = {
        { 0, 3, 1, neural_mod_sensitivity },
        { 0, 3, 0.25f, neural_mod_rate },
        { 0, neural_mod_cluster_bit | 2, 0.375f, neural_mod_rate },
        { 0, 2, -0.125f, neural_mod_rate },
    };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 3, ends, 5, edges, 3, NULL, 0, mods, 4);
    zox_tst_check(brain, "modulated reward graph failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity cluster = children.value[2];
    const int slot[] = { 0 };
    const byte ready = neural_set_learning_rate(world, brain, 0.25f) &&
        neural_set_learning_rate(world, cluster, 0.125f) &&
        neural_enable_plasticity(world, brain, slot, 1) && neural_enable_plasticity(world, cluster, slot, 1);
    zox_tst_check(ready, "could not configure learning for modulated graph");
    if (!ready) {
        return;
    }
    zox_setv(children.value[0], Signal, 1);
    zox_setv(children.value[1], Signal, 1);
    const NeuralConnections* upstream = zox_get(cluster, NeuralConnections);
    const NeuralConnections* outputs = zox_get(brain, NeuralConnections);
    float probabilities[2] = { 0 };
    const lint before = zox_allocation_count();
    const byte tick = neural_evaluate(world, brain) && neural_action_probabilities(world, brain, probabilities, 2) &&
        zox_getv(children.value[3], Signal) == 2 && neural_record_action(world, brain, probabilities, 2, 0);
    const float gradient = 2 * (1 - probabilities[0]);
    neural_apply_reward(world, brain, 1);
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(tick && !allocated && fabsf(outputs->value[0].weight - (1 + 0.5f * gradient)) < 0.000001f &&
        fabsf(upstream->value[0].weight - (1 + 0.375f * gradient)) < 0.000001f && outputs->value[1].weight == 0,
        "activation derivative or per-target reward rate was incorrect");
    zox_tst_check(zox_getv(cluster, NeuralLearningRate) == 0.125f &&
        zox_getv(brain, NeuralLearningRate) == 0.25f, "temporary rate altered baseline");
}

static entity neural_context_brain(ecs* world, byte regulated) {
    const neural_group groups[] = {
        { 2, neural_input }, { 1, neural_cluster }, { 1, neural_cluster }, { 2, neural_output },
    };
    const int ends[] = { 0, 0, 1, 2, 3, 4 };
    const neural_connection edges[] = { { 1, 1 }, { 1, 1 }, { 2, 0 }, { 3, 0 } };
    const neural_modulator mods[] = {
        { 0, neural_mod_cluster_bit | 2, -1, neural_mod_activity },
        { 0, neural_mod_cluster_bit | 3, 1, neural_mod_activity },
    };
    const int slots[] = { 0, 1 };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 4, ends, 6, edges, 4,
        NULL, 0, mods, regulated ? 2 : 0);
    if (brain && (!neural_enable_plasticity(world, brain, slots, 2) ||
        !neural_set_learning_rate(world, brain, 0.3f))) {
        zox_delete(brain);
        return 0;
    }
    return brain;
}

static int neural_context_trials(ecs* world, entity brain, int rounds, uint seed, byte training) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    uint sampling = seed_stream(seed, 187);
    int correct = 0;
    for (int i = 0; i < rounds; i++) {
        const int expected = seed_next_range(&seed, 0, 2);
        zox_getm(children.value[0], Signal)->value = expected ? 1 : -1;
        zox_getm(children.value[1], Signal)->value = 1;
        if (!neural_evaluate(world, brain)) {
            return -1;
        }
        zox_getm(children.value[0], Signal)->value = 0;
        float probabilities[2];
        if (!neural_action_probabilities(world, brain, probabilities, 2)) {
            return -1;
        }
        const int action = neural_sample_action(probabilities, 2, &sampling);
        const byte success = action == expected;
        correct += success;
        if (training) {
            if (!neural_record_action(world, brain, probabilities, 2, action)) {
                return -1;
            }
            neural_apply_reward(world, brain, success ? 1 : -1);
        }
    }
    return correct;
}

static void neural_context_check(ecs* world) {
    enum { evaluation = 512, early = 64, late = 448 };
    const entity brains[] = { neural_context_brain(world, 1), neural_context_brain(world, 0) };
    zox_tst_check(brains[0] && brains[1], "context experiment fixture failed");
    if (!brains[0] || !brains[1]) {
        return;
    }
    int accuracy[2][3];
    const lint before = zox_allocation_count();
    for (int i = 0; i < 2; i++) {
        accuracy[i][0] = neural_context_trials(world, brains[i], evaluation, 648, 0);
        neural_context_trials(world, brains[i], early, 131, 1);
        accuracy[i][1] = neural_context_trials(world, brains[i], evaluation, 648, 0);
        neural_context_trials(world, brains[i], late, 737, 1);
        accuracy[i][2] = neural_context_trials(world, brains[i], evaluation, 648, 0);
    }
    const lint allocated = zox_allocation_count() - before;
    zox_log("[tst] context accuracy out of %i: regulated %i/%i/%i, control %i/%i/%i at 0/%i/%i training trials",
        evaluation, accuracy[0][0], accuracy[0][1], accuracy[0][2],
        accuracy[1][0], accuracy[1][1], accuracy[1][2], early, early + late);
    zox_tst_check(!allocated && accuracy[0][0] == accuracy[1][0] && accuracy[0][1] >= 420 &&
        accuracy[0][2] >= 490 && accuracy[1][1] >= 210 && accuracy[1][1] <= 300 &&
        accuracy[1][2] >= 210 && accuracy[1][2] <= 300, "context regulation failed to improve decisions");
}
