#include <float.h>

static void neural_recurrence_check(ecs* world) {
    const neural_group groups[] = {
        { 1, neural_input }, { 1, neural_individual }, { 2, neural_cluster },
        { 1, neural_cluster }, { 1, neural_output },
    };
    const int ends[] = { 0, 2, 3, 4, 5, 6 };
    const neural_connection edges[] = {
        { 0, 1 }, { neural_delayed_bit | 5, 1 },
        { neural_delayed_bit | 1, 2 }, { neural_delayed_bit | 2, 3 },
        { neural_delayed_bit | 3, 4 }, { neural_delayed_bit | 4, 5 },
    };
    const entity brain = spawn_neural_brain(world, groups, 5, ends, 6, edges, 6);
    const entity twin = spawn_neural_brain(world, groups, 5, ends, 6, edges, 6);
    zox_tst_check(brain && twin, "cyclic hybrid graph failed to spawn");
    if (!brain || !twin) {
        return;
    }
    const entity input = zox_get_ordered_children(world, brain).value[0];
    const entity other_input = zox_get_ordered_children(world, twin).value[0];
    const float expected[] = { 1, 2, 6, 24, 120 };
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const float* signals = zox_get(brain, NeuralSignals)->value;
    const float* other = zox_get(twin, NeuralSignals)->value;
    zox_tst_check(previous && previous->length == 5, "recurrent storage must contain only delayed source IDs");
    byte deterministic = 1;
    byte bounded = 1;
    byte saturated = 0;
    const lint before = zox_allocation_count();
    for (int tick = 0; tick < 512; tick++) {
        zox_getm(input, Signal)->value = tick == 0;
        zox_getm(other_input, Signal)->value = tick == 0;
        deterministic &= neural_evaluate(world, brain) && neural_evaluate(world, twin) &&
            !memcmp(signals, other, 6 * sizeof(float));
        if (tick < 5) {
            for (int i = 1; i < 6; i++) {
                deterministic &= signals[i] == (i == tick + 1 ? expected[tick] : 0);
            }
        }
        for (int i = 1; i < 6; i++) {
            bounded &= fabsf(signals[i]) <= neural_activation_limit;
            saturated |= signals[i] == neural_activation_limit;
        }
    }
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(deterministic, "recurrent edges did not read the previous tick in every representation");
    zox_tst_check(bounded && saturated, "cyclic amplification was unstable");
    zox_tst_check(!allocated, "recurrent evaluation allocated %lld times", (long long) allocated);

    neural_connection invalid[] = { { neural_delayed_bit | 2, 1 } };
    const neural_group small[] = { { 1, neural_input }, { 1, neural_output } };
    const int small_ends[] = { 0, 1 };
    zox_tst_check(!spawn_neural_brain(world, small, 2, small_ends, 2, invalid, 1),
        "out-of-range recurrent source was accepted");
    invalid[0].source = 1;
    zox_tst_check(!spawn_neural_brain(world, small, 2, small_ends, 2, invalid, 1),
        "immediate self loop was accepted");

    invalid[0].source = neural_delayed_bit;
    const entity delayed_input = spawn_neural_brain(world, small, 2, small_ends, 2, invalid, 1);
    zox_tst_check(delayed_input, "delayed sensor failed to spawn");
    if (delayed_input) {
        const ordered_children sensors = zox_get_ordered_children(world, delayed_input);
        zox_setv(sensors.value[0], Signal, 3);
        const byte first_tick = neural_evaluate(world, delayed_input) && zox_getv(sensors.value[1], Signal) == 0;
        zox_setv(sensors.value[0], Signal, 7);
        zox_tst_check(first_tick && neural_evaluate(world, delayed_input) && zox_getv(sensors.value[1], Signal) == 3,
            "a freshly written sensor signal leaked into a delayed edge");
    }
}

static void neural_persistence_check(ecs* world) {
    const neural_group groups[] = {
        { 1, neural_input }, { 1, neural_individual }, { 2, neural_cluster },
        { 1, neural_cluster }, { 1, neural_output },
    };
    const int ends[] = { 0, 1, 2, 3, 4, 5 };
    const neural_connection edges[] = {
        { 0, 2 }, { 0, 2 }, { 0, 2 }, { 0, 2 }, { neural_delayed_bit | 2, 3 },
    };
    const neural_memory memory[] = {
        { 1, 0.5f, 0.4f }, { 2, 1, 0 }, { 3, 1, 0 }, { 4, 1, 0 }, { 5, 0, 1 },
    };
    const entity brain = spawn_neural_brain_with_memory(world, groups, 5, ends, 6, edges, 5, memory, 5);
    zox_tst_check(brain, "memory graph failed to spawn");
    if (!brain) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity input = children.value[0], individual = children.value[1], cluster = children.value[2];
    const entity output = children.value[4];
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const float* signals = zox_get(brain, NeuralSignals)->value;
    zox_tst_check(previous->length == 4, "persistence did not share a delayed slot or threshold used a snapshot");
    zox_setv(input, Signal, 1);
    byte evaluated = neural_evaluate(world, brain);
    zox_setv(input, Signal, 0);
    evaluated &= neural_evaluate(world, brain);
    zox_tst_check(evaluated && signals[1] == 1 && signals[2] == 2 && signals[5] == 6, "decay or retention failed");
    evaluated &= neural_evaluate(world, brain);
    zox_tst_check(evaluated && signals[1] == 0.5f && signals[3] == 2 && signals[4] == 2, "memory decayed early");
    evaluated &= neural_evaluate(world, brain);
    zox_tst_check(evaluated && signals[1] == 0 && signals[4] == 2, "threshold did not clear decayed activation");

    const lint before = zox_allocation_count();
    const byte reset = neural_reset_neuron(world, brain, 2);
    evaluated &= neural_evaluate(world, brain);
    const byte packed_reset = reset && signals[2] == 0 && signals[3] == 2 && signals[4] == 2 &&
        zox_getv(output, Signal) == 0;
    neural_reset_state(world, cluster);
    const byte cluster_reset = signals[3] == 0 && signals[4] == 2;
    zox_getm(input, Signal)->value = 1;
    evaluated &= neural_evaluate(world, brain);
    neural_reset_state(world, individual);
    const byte individual_reset = signals[1] == 0 && !zox_getv(individual, Signal) && signals[4] > 0;
    neural_reset_state(world, brain);
    evaluated &= neural_evaluate(world, brain);
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(evaluated && packed_reset && cluster_reset && individual_reset && signals[4] == 0 &&
        !zox_getv(individual, Signal) && !allocated, "selective or whole-brain reset failed");
    zox_tst_check(zox_get(brain, NeuralConnections)->value[1].weight == 3,
        "reset changed a weight");

    zox_setv(input, Signal, FLT_MAX);
    zox_tst_check(neural_evaluate(world, brain) && signals[2] == neural_activation_limit,
        "large finite inputs were not bounded");
    zox_setv(input, Signal, NAN);
    zox_tst_check(neural_evaluate(world, brain) && signals[0] == 0 && isfinite(signals[4]),
        "non-finite input contaminated recurrent storage");
}

static entity neural_cue_brain(ecs* world, byte remember) {
    const neural_group groups[] = { { 1, neural_input }, { 1, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 1, 2, 3 };
    const uint source = remember ? neural_delayed_bit | 1 : 1;
    const neural_connection edges[] = { { 0, 1 }, { source, 0 }, { source, 0 } };
    const neural_memory memory[] = { { 1, 0.75f, 0 } };
    const int plastic[] = { 0, 1 };
    const entity brain = spawn_neural_brain_with_memory(world, groups, 3, ends, 4, edges, 3,
        memory, remember);
    if (brain && (!neural_enable_plasticity(world, brain, plastic, 2) ||
        !neural_set_learning_rate(world, brain, 0.3f))) {
        zox_delete(brain);
        return 0;
    }
    return brain;
}

static int neural_cue_trials(ecs* world, entity brain, int count, uint seed, byte training) {
    const entity input = zox_get_ordered_children(world, brain).value[0];
    // Keep cue order independent of policy's draws.
    uint sampling = seed_stream(seed, 581);
    int correct = 0;
    for (int i = 0; i < count; i++) {
        neural_reset_state(world, brain);
        const int expected = seed_next_range(&seed, 0, 2);
        zox_getm(input, Signal)->value = expected ? 1 : -1;
        if (!neural_evaluate(world, brain)) {
            return -1;
        }
        zox_getm(input, Signal)->value = 0;
        float probabilities[2];
        if (!neural_evaluate(world, brain) || !neural_action_probabilities(world, brain, probabilities, 2)) {
            return -1;
        }
        const int action = neural_sample_action(probabilities, 2, &sampling);
        correct += action == expected;
        if (training) {
            if (!neural_record_action(world, brain, probabilities, 2, action)) {
                return -1;
            }
            neural_apply_reward(world, brain, action == expected ? 1 : -1);
        }
    }
    return correct;
}

static void neural_delayed_cue_check(ecs* world) {
    enum { trials = 512, training = 800 };
    const entity memory = neural_cue_brain(world, 1);
    const entity control = neural_cue_brain(world, 0);
    zox_tst_check(memory && control, "delayed cue fixtures failed");
    if (!memory || !control) {
        return;
    }
    const lint allocations = zox_allocation_count();
    const int before = neural_cue_trials(world, memory, trials, 1573, 0);
    const int learned = neural_cue_trials(world, memory, training, 4877, 1);
    const int control_training = neural_cue_trials(world, control, training, 4877, 1);
    const int after = neural_cue_trials(world, memory, trials, 1573, 0);
    const int memoryless = neural_cue_trials(world, control, trials, 1573, 0);
    const lint allocated = zox_allocation_count() - allocations;
    zox_log("[tst] delayed cue: %i/%i before, %i/%i after, memoryless %i/%i after equivalent training",
        before, trials, after, trials, memoryless, trials);
    zox_tst_check(before >= 220 && before <= 292 && learned > 700 && control_training > 330 &&
        after >= 500 && memoryless == before, "recurrent policy failed to learn the vanished cue");
    zox_tst_check(!allocated && !zox_has(control, NeuralPrevious),
        "learning allocated during replay or memoryless graph allocated memory state");
}
