static int neural_compare_time(const void* left, const void* right) {
    const double a = *(const double*) left, b = *(const double*) right;
    return (a > b) - (a < b);
}

static void neural_population_report(const char* phase, int count, double* times, int samples) {
    double sum = 0;
    for (int i = 0; i < samples; i++) {
        sum += times[i];
    }
    qsort(times, samples, sizeof(*times), neural_compare_time);
    zox_log("[tst] population %s %i brains: mean %.4f p95 %.4f p99 %.4f CPU ms/sweep",
        phase, count, sum / samples, times[(95 * samples + 99) / 100 - 1],
        times[(99 * samples + 99) / 100 - 1]);
}

static void neural_population_benchmark(ecs* world, byte nonlinear) {
    enum { limit = 10000, samples = 100 };
    const int sizes[] = { 100, 1000, limit };
    entity* brains = zox_malloc(limit * sizeof(*brains));
    float* probabilities = zox_malloc(limit * 2 * sizeof(*probabilities));
    if (!brains || !probabilities) {
        zox_free(brains);
        zox_free(probabilities);
        zox_tst_check(0, "population scratch allocation failed");
        return;
    }
    const lint before = neural_test_heap();
    int count = 0;
    byte valid = 1;
    for (int s = 0; s < 3 && valid; s++) {
        for (; count < sizes[s]; count++) {
            brains[count] = neural_test_training_brain(world, neural_fixture_modulated);
            if (!brains[count]) {
                valid = 0;
                break;
            }
            const neural_activation settings[] = {
                { 7, 0.15f, neural_activation_tanh }, { 16, -0.1f, neural_activation_relu },
            };
            if ((nonlinear && !neural_set_activations(world, brains[count], settings, 2)) ||
                (count && !neural_share_topology(world, brains[count], brains[0]))) {
                zox_delete(brains[count]);
                valid = 0;
                break;
            }
        }
        if (!valid) {
            break;
        }
        const lint heap = neural_test_heap() - before;
        zox_log("[tst] population heap %i brains: %lld bytes, %.1f bytes/brain", count, (long long) heap, (double) heap / count);
        double inference[samples], learning[samples];
        const lint allocations = zox_allocation_count();
        for (int r = 0; r < samples; r++) {
            double start = neural_learning_clock_ms();
            valid &= neural_action_probabilities_batch(world, brains, count, probabilities, 2);
            inference[r] = neural_learning_clock_ms() - start;
            start = neural_learning_clock_ms();
            for (int i = 0; i < count; i++) {
                const float* row = probabilities + 2 * i;
                const int action = row[0] >= row[1] ? 0 : 1;
                valid &= neural_record_action(world, brains[i], row, 2, action);
                neural_apply_reward(world, brains[i], (r & 1) ? -0.05f : 0.05f);
            }
            learning[r] = neural_learning_clock_ms() - start;
        }
        zox_tst_check(zox_allocation_count() == allocations, "ordinary inference or learning allocated");
        neural_population_report("inference", count, inference, samples);
        neural_population_report("learning", count, learning, samples);
    }
    for (int i = 0; i < count; i++) {
        zox_delete(brains[i]);
    }
    count = 0;
    for (int s = 0; s < 3 && valid && !nonlinear; s++) {
        for (; count < sizes[s]; count++) {
            brains[count] = neural_growth_fixture(world, 1);
            if (!brains[count]) {
                valid = 0;
                break;
            }
        }
        if (!valid) {
            break;
        }
        double edits[samples];
        const lint warm = neural_test_heap();
        for (int r = 0; r < samples; r++) {
            for (int i = 0; i < count; i++) {
                for (int tick = 0; tick < 8; tick++) {
                    valid &= neural_evaluate(world, brains[i]);
                }
            }
            const neural_edit add = { .kind = neural_add_connection, .destination = 2, .connection = { 1, 0.5f }, .plastic = 1 };
            const neural_edit cut = { .kind = neural_remove_connection, .destination = 2, .ordinal = 1 };
            const double start = neural_learning_clock_ms();
            for (int i = 0; i < count; i++) {
                valid &= neural_edit_brain(world, brains[i], add) && neural_edit_brain(world, brains[i], cut);
            }
            edits[r] = neural_learning_clock_ms() - start;
        }
        zox_log("[tst] population edit-cycle heap %i brains: %lld bytes drift", count,
            (long long) (neural_test_heap() - warm));
        neural_population_report("add+prune", count, edits, samples);
    }
    for (int i = 0; i < count; i++) {
        zox_delete(brains[i]);
    }
    zox_free(probabilities);
    zox_free(brains);
    zox_tst_check(valid, "population workload failed");
}

static void neural_population_check(ecs* world) {
    neural_population_benchmark(world, 0);
}

static void neural_population_nonlinear_check(ecs* world) {
    neural_population_benchmark(world, 1);
}

static void neural_shared_buffers_check(ecs* world) {
    const entity original = neural_test_training_brain(world, neural_fixture_modulated);
    const entity copy = neural_test_training_brain(world, neural_fixture_modulated);
    zox_tst_check(original && copy && neural_share_topology(world, copy, original), "could not share compatible graph");
    if (!original || !copy) {
        return;
    }
    const ordered_children a = zox_get_ordered_children(world, original);
    const ordered_children b = zox_get_ordered_children(world, copy);
    const entity b_cluster = b.value[4];
    const NeuralConnections* left = zox_get(a.value[4], NeuralConnections);
    const NeuralConnections* right = zox_get(b_cluster, NeuralConnections);
    zox_tst_check(left->sources == right->sources && left->weights != right->weights &&
        zox_get(a.value[4], NeuralNeurons)->value == zox_get(b_cluster, NeuralNeurons)->value &&
        zox_get(original, NeuralMemory)->value == zox_get(copy, NeuralMemory)->value &&
        zox_get(original, NeuralModulators)->value == zox_get(copy, NeuralModulators)->value &&
        zox_get(original, NeuralPrevious)->value != zox_get(copy, NeuralPrevious)->value,
        "immutable or mutable arrays used the wrong ownership");
    float probabilities[4];
    const entity pair[] = { original, copy };
    byte good = 1;
    for (int i = 0; i < 8; i++) {
        good &= neural_action_probabilities_batch(world, pair, 2, probabilities, 2) &&
            !memcmp(probabilities, probabilities + 2, 2 * sizeof(float));
    }
    const float weight = right->weights[0];
    good &= neural_record_action(world, original, probabilities, 2, 0);
    neural_apply_reward(world, original, 1);
    zox_tst_check(good && left->weights[0] != weight && right->weights[0] == weight,
        "shared graph changed first-tick probabilities or suppressed private learning");
    const entity holder = zox_new();
    zox_set_ptr(holder, NeuralConnections, *right);
    const NeuralConnections* cloned = zox_get(holder, NeuralConnections);
    zox_tst_check(cloned && cloned->sources == right->sources && cloned->weights != right->weights &&
        cloned->weights[0] == weight, "ECS copy did not retain the sources and copy the weights");
    zox_delete(original);
    zox_tst_check(neural_action_probabilities(world, copy, probabilities, 2), "deleting the source invalidated shared topology");
    zox_delete(copy);
    zox_tst_check(cloned && cloned->length && cloned->weights[0] == weight,
        "ECS copy did not own its storage after the peer was deleted");
    zox_delete(holder);

    const entity first = neural_growth_fixture(world, 1);
    const entity second = neural_growth_fixture(world, 1);
    if (!first || !second) {
        zox_tst_check(0, "edit sharing fixture failed");
        return;
    }
    const uint* first_sources = zox_get(zox_get_ordered_children(world, first).value[2], NeuralConnections)->sources;
    const neural_edit add = { .kind = neural_add_connection, .destination = 2, .connection = { 1, 2 }, .plastic = 1 };
    const byte separated = neural_share_topology(world, second, first) && neural_edit_brain(world, second, add);
    const NeuralConnections* changed = zox_get(zox_get_ordered_children(world, second).value[2], NeuralConnections);
    zox_tst_check(separated && changed->sources != first_sources && changed->length == 2 && first_sources[0] == 0 &&
        neural_connection_count(world, first) == 3 && neural_connection_count(world, second) == 4,
        "structural edit did not detach shared topology");
    zox_delete(second);
    zox_tst_check(neural_evaluate(world, first), "deleting edited graph invalidated its peer");
    zox_delete(first);
}
