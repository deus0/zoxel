static void neural_activation_gradient_check(ecs* world) {
    const neural_group groups[] = { { 1, neural_input }, { 1, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 1, 2, 2 };
    const neural_connection edges[] = { { 0, 0.4f }, { 1, 1.5f } };
    const neural_activation setting = { 1, 0.2f, neural_activation_tanh };
    const entity brain = spawn_neural_brain(world, groups, 3, ends, 4, edges, 2);
    if (!brain) {
        zox_tst_check(0, "activation fixture failed to spawn");
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity cluster = children.value[1];
    const int plastic[] = { 0 };
    const byte ready = neural_set_activations(world, brain, &setting, 1) &&
        neural_enable_plasticity(world, cluster, plastic, 1);
    zox_tst_check(ready, "could not configure activation gradient fixture");
    if (!ready) {
        return;
    }
    const neural_activation invalid = { 0, 1, neural_activation_relu };
    zox_tst_check(!neural_set_activations(world, brain, &invalid, 1), "accepted a sensor activation");
    zox_setv(children.value[0], Signal, 0.75f);
    const NeuralConnections* weights = zox_get(cluster, NeuralConnections);
    const lint before = zox_allocation_count();
    float probability[2];
    weights->weights[0] = 0.399f;
    byte ok = neural_action_probabilities(world, brain, probability, 2);
    const float low = logf(probability[0]);
    weights->weights[0] = 0.401f;
    ok &= neural_action_probabilities(world, brain, probability, 2);
    const float high = logf(probability[0]);
    weights->weights[0] = 0.4f;
    ok &= neural_action_probabilities(world, brain, probability, 2) &&
        neural_record_action(world, brain, probability, 2, 0);
    const float trace = zox_get(cluster, NeuralTraces)->value[0].value;
    zox_tst_check(ok && fabsf(zox_getv(children.value[2], Signal) - 1.5f * tanhf(0.5f)) < 0.000001f &&
        fabsf(trace - (high - low) / 0.002f) < 0.0001f, "tanh forward value or finite-difference gradient");
    zox_tst_check(zox_allocation_count() == before, "nonlinear evaluation or credit allocated");
    zox_delete(brain);
}

static void neural_numeric_check(ecs* world) {
    const neural_group groups[] = { { 2, neural_input }, { 2, neural_output } };
    const int ends[] = { 0, 0, 2, 3 };
    neural_connection edges[] = { { 0, FLT_MAX }, { 1, -FLT_MAX }, { 1, FLT_MAX } };
    const neural_activation bias = { 2, 0.25f, neural_activation_linear };
    for (int recurrent = 0; recurrent < 2; recurrent++) {
        if (recurrent) {
            edges[0].source |= neural_delayed_bit;
            edges[1].source |= neural_delayed_bit;
            edges[2].source |= neural_delayed_bit;
        }
        const entity brain = spawn_neural_brain(world, groups, 2, ends, 4, edges, 3);
        zox_tst_check(brain, "numeric fixture failed");
        if (!brain) {
            return;
        }
        const ordered_children children = zox_get_ordered_children(world, brain);
        zox_setv(children.value[0], Signal, INFINITY);
        zox_setv(children.value[1], Signal, FLT_MAX);
        const byte ok = neural_evaluate(world, brain) && (!recurrent || neural_evaluate(world, brain));
        zox_tst_check(ok && zox_getv(children.value[2], Signal) == 0 &&
            zox_getv(children.value[3], Signal) == neural_activation_limit,
            "overflow cancellation or saturation differs for recurrent=%i", recurrent);
        zox_tst_check(neural_set_activations(world, brain, &bias, 1) && neural_evaluate(world, brain) &&
            zox_getv(children.value[2], Signal) == 0.25f,
            "bias was lost after cancellation for recurrent=%i", recurrent);
        zox_delete(brain);
    }
}

static void neural_invalid_tick_check(ecs* world) {
    const neural_group groups[] = { { 1, neural_input }, { 1, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 1, 2, 2 };
    const neural_connection edges[] = { { 0, 1 }, { neural_delayed_bit | 1, 1 } };
    const entity brain = spawn_neural_brain(world, groups, 3, ends, 4, edges, 2);
    if (!brain) {
        zox_tst_check(0, "invalid tick fixture failed to spawn");
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity input = children.value[0], cluster = children.value[1], tail = children.value[3];
    neural_cluster_policy policy = neural_test_policy;
    policy.baseline = 1;
    const byte ready = neural_enable_growth(world, brain, neural_test_growth_limits) &&
        neural_schedule_cluster(world, cluster, policy);
    zox_tst_check(ready, "invalid tick fixture setup failed");
    if (!ready) {
        return;
    }
    zox_setv(input, Signal, 1);
    zox_tst_check(neural_evaluate(world, brain), "valid tick failed");
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralGrowth* growth = zox_get(brain, NeuralGrowth);
    const NeuralSchedule* schedule = zox_get(brain, NeuralSchedule);
    const NeuralClusterSchedule* state = zox_get(cluster, NeuralClusterSchedule);
    float values[4];
    memcpy(values, signals->value, sizeof(values));
    const float prior = previous->value[0].value;
    const ulong ticks = growth->ticks;
    byte schedule_before[sizeof(*schedule)], state_before[sizeof(*state)];
    memcpy(schedule_before, schedule, sizeof(*schedule));
    memcpy(state_before, state, sizeof(*state));
    zox_setv(input, Signal, 2);
    const entity batch[] = { brain, 0 };
    float scores[] = { -9, -9, -9, -9 };
    const byte rejected = !neural_action_probabilities(world, brain, scores, 1) &&
        !neural_action_probabilities_batch(world, batch, 2, scores, 2);
    zox_delete(tail);
    zox_tst_check(rejected && !neural_evaluate(world, brain) && growth->ticks == ticks &&
        !memcmp(values, signals->value, sizeof(values)) && previous->value[0].value == prior &&
        !memcmp(schedule_before, schedule, sizeof(*schedule)) && !memcmp(state_before, state, sizeof(*state)) &&
        scores[0] == -9 && scores[1] == -9 && scores[2] == -9 && scores[3] == -9,
        "rejected evaluation changed brain state or caller output");
    zox_delete(brain);
}

static void neural_activation_edit_check(ecs* world) {
    const neural_group groups[] = { { 1, neural_input }, { 2, neural_cluster }, { 1, neural_output } };
    const int ends[] = { 0, 0, 0, 0 };
    const neural_activation settings[] = {
        { 1, 0.5f, neural_activation_relu }, { 3, -0.25f, neural_activation_linear },
    };
    const entity brain = spawn_neural_brain(world, groups, 3, ends, 4, NULL, 0);
    const entity peer = spawn_neural_brain(world, groups, 3, ends, 4, NULL, 0);
    const byte ready = brain && peer && neural_enable_growth(world, brain, neural_test_growth_limits) &&
        neural_set_activations(world, brain, settings, 2) && neural_set_activations(world, peer, settings, 2) &&
        neural_share_topology(world, brain, peer);
    zox_tst_check(ready, "activation edit fixture failed");
    if (!ready) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity cluster = children.value[1];
    const neural_activation* shared = zox_get(peer, NeuralActivations)->value;
    const byte same = zox_get(brain, NeuralActivations)->value == shared;
    const byte edited = neural_edit_brain(world, brain, (neural_edit) { .kind = neural_add_neuron, .cluster = cluster }) &&
        neural_edit_brain(world, brain, (neural_edit) { .kind = neural_remove_neuron, .destination = 1 });
    float value = 0;
    zox_tst_check(same && edited && zox_get(brain, NeuralActivations)->length == 1 &&
        shared[1].neuron == 3 && neural_evaluate(world, brain) &&
        neural_stable_signal(world, brain, 3, &value) && value == -0.25f,
        "structural edit lost or mutated shared activation settings");
    zox_delete(brain);
    zox_tst_check(neural_evaluate(world, peer) && zox_get(peer, NeuralSignals)->value[1] == 0.5f,
        "activation buffer failed after deleting a former owner");
    zox_delete(peer);
}

static void neural_activation_binary_check(ecs* world) {
    const byte dna[] = { 1, 144, 128 };
    const entity brain = spawn_binary_brain(world, spawn_genome(world, dna, sizeof(dna)));
    const neural_activation setting = { 2, -0.25f, neural_activation_relu };
    if (!brain || !neural_set_activations(world, brain, &setting, 1)) {
        zox_tst_check(0, "binary activation fixture failed");
        return;
    }
    const float sensors[] = { 1, 0 }, invalid[] = { 9, NAN }, closed[] = { -1, 0 };
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity input = children.value[0];
    const NeuralConnections* edges = zox_get(brain, NeuralConnections);
    const float probability = binary_brain_probability(world, brain, sensors);
    zox_tst_check(fabsf(probability - 0.5621765f) < 0.000001f &&
        binary_brain_probability(world, brain, invalid) == 0.5f && zox_getv(input, Signal) == 1,
        "binary forward activation or invalid observation handling failed");
    binary_brain_reinforce(world, brain, sensors, 1, probability, 1, 0.5f);
    const float weight = edges->weights[0];
    binary_brain_reinforce(world, brain, closed, 1, 0.5f, 1, 0.5f);
    zox_tst_check(fabsf(weight - (0.5f + 0.5f * (1 - probability))) < 0.000001f &&
        weight == edges->weights[0], "binary ReLU credit did not match its gate");
    zox_delete(brain);
}

static int neural_xor_trials(ecs* world, entity brain, byte train, uint seed) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    int correct = 0;
    const int rounds = train ? 4096 : 4;
    for (int i = 0; i < rounds; i++) {
        const int sample = train ? seed_next_range(&seed, 0, 4) : i;
        const int a = sample & 1, b = sample >> 1;
        zox_getm(children.value[0], Signal)->value = a;
        zox_getm(children.value[1], Signal)->value = b;
        float probability[2];
        if (!neural_action_probabilities(world, brain, probability, 2)) {
            return -1;
        }
        const int action = train ? neural_sample_action(probability, 2, &seed) : probability[1] > probability[0];
        const byte right = action == (a ^ b);
        correct += right;
        if (train) {
            if (!neural_record_action(world, brain, probability, 2, action)) {
                return -1;
            }
            neural_apply_reward(world, brain, right ? 1 : -1);
        }
    }
    return correct;
}

static void neural_xor_check(ecs* world) {
    const neural_group groups[] = { { 2, neural_input }, { 2, neural_cluster }, { 2, neural_output } };
    const int ends[] = { 0, 0, 2, 4, 4, 6 };
    const neural_connection edges[] = { { 0, 1 }, { 1, 1 }, { 0, 1 }, { 1, 1 }, { 2, 0 }, { 3, 0 } };
    const int plastic[] = { 0, 1 };
    for (int nonlinear = 0; nonlinear < 2; nonlinear++) {
        const neural_activation_kind kind = nonlinear ? neural_activation_relu : neural_activation_linear;
        const neural_activation settings[] = { { 2, 0, kind }, { 3, -1, kind }, { 5, -1, neural_activation_linear } };
        const entity brain = spawn_neural_brain(world, groups, 3, ends, 6, edges, 6);
        const byte ready = brain && neural_set_activations(world, brain, settings, 3) &&
            neural_enable_plasticity(world, brain, plastic, 2) && neural_set_learning_rate(world, brain, 0.3f);
        zox_tst_check(ready, "XOR policy setup failed");
        if (!ready) {
            return;
        }
        const lint allocations = zox_allocation_count();
        const int before = neural_xor_trials(world, brain, 0, 0);
        const int trained = neural_xor_trials(world, brain, 1, 6471);
        const int after = neural_xor_trials(world, brain, 0, 0);
        zox_log("[tst] XOR %s: %i/4 before, %i/4 after, %i/4096 during training",
            nonlinear ? "ReLU" : "linear", before, after, trained);
        zox_tst_check(before == 2 && trained >= 0 && (nonlinear ? after == 4 : after >= 0 && after < 4) &&
            allocations == zox_allocation_count(), "XOR learning or steady-state allocation regression");
        zox_delete(brain);
    }
}
