static const neural_cluster_policy neural_test_policy = {
    .baseline = 0.2f,
    .sleep_threshold = 0.3f,
    .wake_threshold = 0.55f,
    .active_threshold = 0.85f,
    .active_period = 1,
    .reduced_period = 3,
};

static void neural_cluster_states_check(ecs* world) {
    const neural_group groups[] = { { 3, neural_input }, { 1, neural_cluster }, { 2, neural_cluster }, { 1, neural_output } };
    const int ends[] = { 0, 0, 0, 1, 2, 3, 4 };
    const neural_connection edges[] = { { 0, 1 }, { 0, 1 }, { 0, 2 }, { 4, 1 } };
    const neural_modulator mods[] = {
        { 1, neural_mod_cluster_bit | 4, 0.8f, neural_mod_attention },
        { 2, neural_mod_cluster_bit | 4, -1, neural_mod_activity },
        { 3, neural_mod_cluster_bit | 4, 0.1f, neural_mod_attention },
    };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 4, ends, 7, edges, 4, NULL, 0, mods, 3);
    zox_tst_check(brain, "attention fixture failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity drive = children.value[0], cue = children.value[1], inhibit = children.value[2];
    const entity cluster = children.value[4], output = children.value[5];
    const byte scheduled = neural_schedule_cluster(world, cluster, neural_test_policy);
    zox_tst_check(scheduled, "could not schedule attention fixture");
    if (!scheduled) {
        return;
    }
    const NeuralClusterSchedule* state = zox_get(cluster, NeuralClusterSchedule);
    const lint before = zox_allocation_count();
    zox_getm(drive, Signal)->value = 1;
    zox_getm(cue, Signal)->value = 0.5f;
    const byte sleeping = neural_evaluate(world, brain) && state->activity == neural_cluster_dormant &&
        !state->evaluated && zox_getv(output, Signal) == 0;
    zox_getm(cue, Signal)->value = 0.2f;
    const byte woke = neural_evaluate(world, brain) && state->activity == neural_cluster_reduced &&
        state->evaluated && zox_getv(output, Signal) == 1;
    zox_getm(cue, Signal)->value = 1;
    zox_getm(drive, Signal)->value = 2;
    const byte held = neural_evaluate(world, brain) && state->activity == neural_cluster_reduced &&
        !state->evaluated && zox_getv(output, Signal) == 1;
    zox_getm(inhibit, Signal)->value = 1;
    const byte active = neural_evaluate(world, brain) && state->activity == neural_cluster_active &&
        state->evaluated && zox_getv(output, Signal) == 2;
    zox_getm(drive, Signal)->value = 3;
    zox_getm(inhibit, Signal)->value = 0;
    const byte suppressed = neural_evaluate(world, brain) && state->activity == neural_cluster_dormant &&
        !state->evaluated && zox_getv(output, Signal) == 2;
    const byte awakened = neural_evaluate(world, brain) && state->activity == neural_cluster_active &&
        state->evaluated && zox_getv(output, Signal) == 3;
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(sleeping && woke && held && active && suppressed && awakened,
        "attention priority, hysteresis, or waking tick was incorrect");
    zox_tst_check(!allocated, "scheduling allocated in steady state");
}

static entity neural_budget_fixture(ecs* world, byte reverse) {
    const neural_group groups[] = { { 1, neural_input }, { 1, neural_cluster }, { 1, neural_cluster }, { 1, neural_cluster } };
    const int ends[] = { 0, 1, 2, 3 };
    const neural_connection edges[] = { { 0, 1 }, { 0, 1 }, { 0, 1 } };
    const entity brain = spawn_neural_brain(world, groups, 4, ends, 4, edges, 3);
    if (!brain || !neural_set_schedule_budget(world, brain, 1)) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < 3; i++) {
        const int j = reverse ? 2 - i : i;
        neural_cluster_policy policy = neural_test_policy;
        policy.priority = j == 2 ? 31 : 0;
        policy.baseline = 1;
        if (!neural_schedule_cluster(world, children.value[j + 1], policy)) {
            return 0;
        }
    }
    return brain;
}

static void neural_budget_check(ecs* world) {
    const entity brain = neural_budget_fixture(world, 0), twin = neural_budget_fixture(world, 1);
    zox_tst_check(brain && twin, "budget fixtures failed to spawn");
    if (!brain || !twin) {
        return;
    }
    const ordered_children left = zox_get_ordered_children(world, brain);
    const ordered_children right = zox_get_ordered_children(world, twin);
    const int fair_order[] = { 0, 1, 2 };
    int runs[3] = { 0 };
    byte valid = 1;
    const lint before = zox_allocation_count();
    for (int tick = 0; tick < 48; tick++) {
        const int expected = tick % 4 == 3 ? fair_order[tick / 4 % 3] : 2;
        valid &= neural_evaluate(world, brain) && neural_evaluate(world, twin);
        int count = 0;
        for (int i = 0; i < 3; i++) {
            const byte ran = zox_get(left.value[i + 1], NeuralClusterSchedule)->evaluated;
            const byte other = zox_get(right.value[i + 1], NeuralClusterSchedule)->evaluated;
            count += ran;
            runs[i] += ran;
            valid &= ran == other && ran == (i == expected);
        }
        valid &= count == 1;
    }
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(valid && runs[0] == 4 && runs[1] == 4 && runs[2] == 40,
        "budget, repeatability, priority or lower-priority fairness failed");
    zox_tst_check(!allocated, "bounded planning allocated in steady state");
    zox_tst_check(neural_set_schedule_budget(world, brain, 0) && neural_evaluate(world, brain) &&
        zox_get(left.value[1], NeuralClusterSchedule)->evaluated && zox_get(left.value[2], NeuralClusterSchedule)->evaluated &&
        zox_get(left.value[3], NeuralClusterSchedule)->evaluated, "unlimited budget did not restore all due clusters");

    const neural_group groups[] = { { 1, neural_input }, { 1, neural_cluster }, { 1, neural_cluster } };
    const int ends[] = { 0, 1, 2 };
    const neural_connection edges[] = { { 0, 1 }, { 0, 1 } };
    const neural_modulator mods[] = {
        { 0, neural_mod_cluster_bit | 1, 0.2f, neural_mod_attention },
        { 0, neural_mod_cluster_bit | 2, -0.2f, neural_mod_attention },
    };
    const entity competition = spawn_neural_brain_with_modulation(world, groups, 3, ends, 3, edges, 2, NULL, 0, mods, 2);
    zox_tst_check(competition, "competing clusters failed to spawn");
    if (!competition) {
        return;
    }
    const ordered_children competing = zox_get_ordered_children(world, competition);
    neural_cluster_policy policy = neural_test_policy;
    policy.baseline = 0.8f;
    policy.active_threshold = 0.6f;
    const byte ready = neural_schedule_cluster(world, competing.value[1], policy) &&
        neural_schedule_cluster(world, competing.value[2], policy) && neural_set_schedule_budget(world, competition, 1);
    zox_setv(competing.value[0], Signal, -1);
    const byte neutral = neural_evaluate(world, competition) && zox_get(competing.value[1], NeuralClusterSchedule)->evaluated;
    zox_tst_check(ready && neutral && neural_evaluate(world, competition) &&
        zox_get(competing.value[2], NeuralClusterSchedule)->evaluated,
        "stronger attention did not win against a competing eligible cluster");
}

static void neural_dormant_memory_check(ecs* world) {
    const neural_group groups[] = {
        { 2, neural_input }, { 1, neural_cluster }, { 1, neural_cluster }, { 1, neural_output },
    };
    const int ends[] = { 0, 0, 1, 2, 4 };
    const neural_connection edges[] = { { 0, 1 }, { 2, 1 }, { 2, 1 }, { neural_delayed_bit | 2, 1 } };
    const neural_memory memory[] = { { 2, 0.5f, 0 }, { 3, 0.5f, 0 } };
    const neural_modulator mods[] = { { 1, neural_mod_cluster_bit | 2, 1, neural_mod_attention } };
    const entity brain = spawn_neural_brain_with_modulation(world, groups, 4, ends, 5, edges, 4, memory, 2, mods, 1);
    zox_tst_check(brain, "dormant memory fixture failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity drive = children.value[0], cue = children.value[1], cluster = children.value[2];
    const float* signals = zox_get(brain, NeuralSignals)->value;
    zox_tst_check(neural_schedule_cluster(world, cluster, neural_test_policy), "could not schedule recurrent cluster");
    zox_setv(cue, Signal, 1);
    byte valid = neural_evaluate(world, brain);
    zox_setv(cue, Signal, 0);
    zox_setv(drive, Signal, 4);
    valid &= neural_evaluate(world, brain) && signals[2] == 4 && signals[3] == 4;
    zox_setv(drive, Signal, 32);
    valid &= neural_evaluate(world, brain) && signals[2] == 4 && signals[3] == 6 && signals[4] == 8;
    zox_setv(cue, Signal, 1);
    valid &= neural_evaluate(world, brain) && signals[2] == 4 && signals[3] == 7 && signals[4] == 8;
    zox_setv(drive, Signal, 0);
    valid &= neural_evaluate(world, brain) && signals[2] == 2 && signals[4] == 6 &&
        zox_get(cluster, NeuralConnections)->value[0].weight == 1;
    zox_tst_check(valid, "sleep failed to hold recurrent state, discard inputs or preserve downstream memory");
}

static void neural_scheduled_learning_check(ecs* world) {
    const neural_group groups[] = { { 1, neural_input }, { 1, neural_cluster }, { 1, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 1, 2, 4, 4 };
    const neural_connection edges[] = { { 0, 1 }, { 0, 1 }, { 1, 1 }, { 2, 1 } };
    const entity brain = spawn_neural_brain(world, groups, 4, ends, 5, edges, 4);
    zox_tst_check(brain, "mixed-frequency learning fixture failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity fast = children.value[1], slow = children.value[2];
    neural_cluster_policy policy = neural_test_policy;
    const int plastic[] = { 0 };
    policy.baseline = 1;
    byte ready = neural_schedule_cluster(world, fast, policy);
    policy.baseline = 0.6f;
    ready &= neural_schedule_cluster(world, slow, policy) && neural_enable_plasticity(world, fast, plastic, 1) &&
        neural_enable_plasticity(world, slow, plastic, 1) && neural_set_learning_rate(world, brain, 0.25f) &&
        neural_set_trace_decay(world, brain, 0.5f);
    zox_tst_check(ready, "could not configure mixed-frequency learning");
    if (!ready) {
        return;
    }
    zox_setv(children.value[0], Signal, 1);
    const lint before = zox_allocation_count();
    float probs[2] = { 0 };
    const byte first = neural_action_probabilities(world, brain, probs, 2) &&
        neural_record_action(world, brain, probs, 2, 0);
    const float gradient = 1 - probs[0];
    const byte second = neural_action_probabilities(world, brain, probs, 2) &&
        zox_get(fast, NeuralClusterSchedule)->evaluated && !zox_get(slow, NeuralClusterSchedule)->evaluated &&
        neural_record_action(world, brain, probs, 2, 0);
    neural_apply_reward(world, brain, 1);
    const float fast_weight = zox_get(fast, NeuralConnections)->value[0].weight;
    const float slow_weight = zox_get(slow, NeuralConnections)->value[0].weight;
    const byte cadence = neural_evaluate(world, brain) && !zox_get(slow, NeuralClusterSchedule)->evaluated &&
        neural_evaluate(world, brain) && zox_get(slow, NeuralClusterSchedule)->evaluated;
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(first && second && cadence && !allocated &&
        fabsf(fast_weight - (1 + 0.375f * gradient)) < 0.000001f &&
        fabsf(slow_weight - (1 + 0.125f * gradient)) < 0.000001f,
        "held cluster received fresh credit, lost delayed credit or ran on the wrong cadence");
}
