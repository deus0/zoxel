// Format 1 stores one offset-binary birth weight per sensor.
entity spawn_binary_brain(ecs* world, entity genome_entity) {
    if (world != zox_world_of(world) || !zox_valid(genome_entity) || !zox_has(genome_entity, Genome)) {
        return 0;
    }
    const Genome* genome = zox_get(genome_entity, Genome);
    if (genome->length < 2 || genome->length > 256 || genome->value[0] != 1) {
        return 0;
    }
    const int count = genome->length - 1;
    const neural_group groups[] = { { count, neural_input }, { 1, neural_output } };
    int ends[256] = { 0 };
    neural_connection edges[255];
    for (int i = 0; i < count; i++) {
        edges[i] = (neural_connection) { i, ((int) genome->value[i + 1] - 128) / 32.0f };
    }
    ends[count] = count;
    const entity brain = spawn_neural_brain(world, groups, 2, ends, count + 1, edges, count);
    if (brain) {
        zox_add(brain, BinaryBrain);
        zox_link(world, brain, GenomeLink, genome_entity);
    }
    return brain;
}

// Probability of action 1 from the shared graph's single output.
float binary_brain_probability(ecs* world, entity brain, const float* sensors) {
    if (!zox_valid(brain) || !zox_has(brain, BinaryBrain) || !sensors) {
        return 0.5f;
    }
    const NeuralConnections* edges = zox_get(brain, NeuralConnections);
    if (!edges) {
        return 0.5f;
    }
    const int count = edges->length;
    const ordered_children children = zox_get_ordered_children(world, brain);
    if (children.length != count + 1 || !neural_validate_tick(world, brain, 1)) {
        return 0.5f;
    }
    for (int i = 0; i < count; i++) {
        if (!isfinite(sensors[i])) {
            return 0.5f;
        }
    }
    for (int i = 0; i < count; i++) {
        zox_getm(children.value[i], Signal)->value = sensors[i];
    }
    float score;
    neural_evaluate_tick(world, brain, &score);
    return 1.0f / (1.0f + expf(-score));
}

// Credit uses the observation and probability at sampling time.
// For a Bernoulli policy, d log P(action) / d score = action - probability.
void binary_brain_reinforce(ecs* world, entity brain, const float* sensors,
    byte action, float probability, float reward, float rate)
{
    if (!zox_valid(brain) || !zox_has(brain, BinaryBrain) || !sensors || action > 1 ||
        !(probability >= 0 && probability <= 1) || !isfinite(reward) || !isfinite(rate)) {
        return;
    }
    const NeuralConnections* edges = zox_get(brain, NeuralConnections);
    const double update = (double) rate * reward * (action - probability);
    if (!edges || update == 0 || (uint) edges->length > 255) {
        return;
    }
    float bounded[255];
    for (int i = 0; i < edges->length; i++) {
        if (!isfinite(sensors[i])) {
            return;
        }
        bounded[i] = neural_bounded_activation(sensors[i]);
    }
    const neural_activation* setting = neural_activation_at(zox_get(brain, NeuralActivations), edges->length);
    const float linear = neural_bounded_activation(neural_sum(bounded, edges, 0, edges->length) +
        (setting ? setting->bias : 0));
    if (fabsf(linear) >= neural_activation_limit) {
        return;
    }
    const double slope = setting
        ? neural_nonlinearity_slope(neural_nonlinearity(linear, setting->kind), setting->kind) : 1;
    const double credit = update * slope;
    if (credit == 0) {
        return;
    }
    for (int i = 0; i < edges->length; i++) {
        edges->weights[i] = fmax(-8, fmin(8, edges->weights[i] + credit * bounded[edges->sources[i]]));
    }
}
