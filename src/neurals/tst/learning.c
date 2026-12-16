#include <float.h>

static void neural_actions_check(ecs* world) {
    (void) world;
    float scores[] = { 1000, 1001, 1002 };
    zox_tst_check(neural_softmax(scores, 3) && fabsf(scores[0] - 0.09003057f) < 0.000001f &&
        fabsf(scores[1] - 0.24472847f) < 0.000001f && fabsf(scores[2] - 0.66524096f) < 0.000001f,
        "softmax of large, competing scores");
    float extremes[] = { -FLT_MAX, FLT_MAX, 0 };
    zox_tst_check(neural_softmax(extremes, 3) && extremes[0] == 0 && extremes[1] == 1 && extremes[2] == 0,
        "softmax overflowed for finite extreme logits");
    float invalid[] = { 1, INFINITY };
    zox_tst_check(!neural_softmax(invalid, 2) && invalid[0] == 1, "accepted a non-finite score");

    uint first = 0, second = 0;
    int sampled[3] = { 0 };
    byte same = 1;
    for (int i = 0; i < 4096; i++) {
        const int a = neural_sample_action(scores, 3, &first);
        const int b = neural_sample_action(scores, 3, &second);
        if (a < 0 || a >= 3 || a != b) {
            same = 0;
            break;
        }
        sampled[a]++;
    }
    zox_tst_check(same && sampled[0] > 290 && sampled[0] < 460 && sampled[1] > 870 &&
        sampled[1] < 1130 && sampled[2] > 2550 && sampled[2] < 2900,
        "seeded draws were nondeterministic or differed from the weighted distribution");
    zox_tst_check(neural_sample_action(extremes, 3, &first) == 1 &&
        neural_sample_action(invalid, 2, &first) == -1, "invalid or zero-weight sample");
}

static entity neural_credit_fixture(ecs* world) {
    const neural_group groups[] = {
        { 1, neural_input }, { 1, neural_cluster }, { 1, neural_individual },
        { 1, neural_cluster }, { 3, neural_output },
    };
    const int ends[] = { 0, 1, 2, 3, 4, 5, 6 };
    const neural_connection edges[] = {
        { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 3, 0 }, { 3, -1 },
    };
    return spawn_neural_brain(world, groups, 5, ends, 7, edges, 6);
}

static void neural_credit_check(ecs* world) {
    const entity brain = neural_credit_fixture(world);
    const entity sibling = neural_credit_fixture(world);
    zox_tst_check(brain && sibling, "credit graph creation failed");
    if (!brain || !sibling) {
        return;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const entity input = children.value[0], first = children.value[1], second = children.value[3];
    const int slot[] = { 0 }, output_slot[] = { 1 };
    const int duplicate[] = { 1, 1 };
    zox_tst_check(!neural_enable_plasticity(world, brain, duplicate, 2) &&
        !zox_has(brain, NeuralGradients), "invalid plastic selection allocated state");
    const byte configured = neural_enable_plasticity(world, first, slot, 1) &&
        neural_enable_plasticity(world, second, slot, 1) &&
        neural_enable_plasticity(world, brain, output_slot, 1) &&
        neural_set_learning_rate(world, brain, 0.25f) && neural_set_learning_rate(world, second, 0.75f) &&
        neural_set_trace_decay(world, brain, 0.5f);
    zox_tst_check(configured, "could not configure plastic edges");
    if (!configured) {
        return;
    }
    const NeuralConnections* head = zox_get(brain, NeuralConnections);
    const NeuralConnections* a = zox_get(first, NeuralConnections), *b = zox_get(second, NeuralConnections);
    float probs[3];
    zox_setv(input, Signal, 1);
    const lint before = zox_allocation_count();
    byte recorded = neural_action_probabilities(world, brain, probs, 3) &&
        neural_record_action(world, brain, probs, 3, 0);
    const float delayed = 0.5f * ((1 - probs[0]) + probs[2]);
    const float inherited = zox_get(brain, NeuralTraces)->value[0].value;
    zox_getm(input, Signal)->value = 0;
    recorded &= neural_action_probabilities(world, brain, probs, 3) &&
        neural_record_action(world, brain, probs, 3, 1);
    neural_apply_reward(world, brain, 0);
    neural_apply_reward(world, brain, NAN);
    const byte unchanged = a->value[0].weight == 1 && b->value[0].weight == 1 &&
        head->value[1].weight == 1;
    neural_apply_reward(world, brain, 1);
    const byte improved = fabsf(a->value[0].weight - (1 + 0.25f * delayed)) < 0.000001f &&
        fabsf(b->value[0].weight - (1 + 0.75f * delayed)) < 0.000001f &&
        fabsf(head->value[1].weight - (1 + 0.125f * inherited)) < 0.000001f;
    neural_apply_reward(world, brain, -1);
    const byte reversed = fabsf(a->value[0].weight - 1) < 0.000001f &&
        fabsf(b->value[0].weight - 1) < 0.000001f;
    neural_apply_reward(world, brain, FLT_MAX);
    const byte clamped = a->value[0].weight == 8 && b->value[0].weight == 8 && head->value[1].weight == 8;
    neural_clear_traces(world, brain);
    neural_apply_reward(world, brain, -FLT_MAX);
    const lint allocated = zox_allocation_count() - before;
    zox_tst_check(recorded && unchanged && improved && reversed, "delayed, zero or signed credit was wrong");
    zox_tst_check(clamped && a->value[0].weight == 8 && b->value[0].weight == 8, "clamping or trace reset failed");
    zox_tst_check(head->value[0].weight == 1 && head->value[2].weight == 0 && head->value[3].weight == -1,
        "fixed individual edge changed while transmitting credit");
    zox_tst_check(allocated == 0, "multi-action inference and learning made allocator calls");
    const ordered_children sister = zox_get_ordered_children(world, sibling);
    zox_setv(sister.value[0], Signal, 1);
    zox_tst_check(neural_action_probabilities(world, sibling, probs, 3) &&
        fabsf(probs[0] - 0.66524096f) < 0.000001f &&
        !zox_has(sibling, NeuralGradients) && !zox_has(sister.value[1], NeuralTraces),
        "untrained sibling changed or allocated learning state");
    const entity sister_cluster = sister.value[1];
    const byte sister_ready = neural_enable_plasticity(world, sister_cluster, slot, 1) &&
        neural_set_learning_rate(world, sibling, 0.25f);
    zox_tst_check(sister_ready && neural_record_action(world, sibling, probs, 3, 0),
        "sibling failed to learn independently");
    neural_apply_reward(world, sibling, -1);
    zox_tst_check(zox_get(sister_cluster, NeuralConnections)->value[0].weight < 1 &&
        a->value[0].weight == 8, "sibling penalty affected the first brain");
}

static int neural_competing_trials(ecs* world, entity brain, int rounds, uint seed, byte training) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    int correct = 0;
    for (int round = 0; round < rounds; round++) {
        const int context = seed_next_range(&seed, 0, 3);
        for (int i = 0; i < 3; i++) {
            zox_getm(children.value[i], Signal)->value = i == context;
        }
        float probs[3];
        if (!neural_action_probabilities(world, brain, probs, 3)) {
            return -1;
        }
        const int action = neural_sample_action(probs, 3, &seed);
        const byte success = action == (context + 1) % 3;
        correct += success;
        if (training) {
            if (!neural_record_action(world, brain, probs, 3, action)) {
                return -1;
            }
            neural_apply_reward(world, brain, success ? 1 : -1);
        }
    }
    return correct;
}

static void neural_competing_check(ecs* world) {
    const neural_group groups[] = { { 3, neural_input }, { 3, neural_output } };
    const int ends[] = { 0, 0, 0, 3, 6, 9 };
    const neural_connection edges[] = {
        { 0, 0 }, { 1, 0 }, { 2, 0 }, { 0, 0 }, { 1, 0 }, { 2, 0 }, { 0, 0 }, { 1, 0 }, { 2, 0 },
    };
    const int plastic[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };
    const entity brain = spawn_neural_brain(world, groups, 2, ends, 6, edges, 9);
    const byte ready = brain && neural_enable_plasticity(world, brain, plastic, 9) &&
        neural_set_learning_rate(world, brain, 0.2f);
    zox_tst_check(ready, "competing action fixture failed");
    if (!ready) {
        return;
    }
    const int before = neural_competing_trials(world, brain, 900, 9042, 0);
    const int trained = neural_competing_trials(world, brain, 1200, 6471, 1);
    const int after = neural_competing_trials(world, brain, 900, 9042, 0);
    zox_log("[tst] competing actions: %i/900 before, %i/900 after, %i/1200 during training", before, after, trained);
    zox_tst_check(before >= 250 && before <= 350 && trained > 900 && after >= 860,
        "seeded competing policy did not improve");
}
