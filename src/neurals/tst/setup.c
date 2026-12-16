static void neural_setup_check(ecs* world) {
    const neural_group groups[] = { { 1, neural_input }, { 1, neural_cluster } };
    const int ends[] = { 0, 1 };
    const neural_connection edges[] = { { 0, 1 } };
    const int plastic[] = { 0 };
    const neural_cluster_policy policy = { 1, 0.1f, 0.2f, 0.5f, 1, 2, 0 };
    const entity brain = spawn_neural_brain(world, groups, 2, ends, 2, edges, 1);
    zox_tst_check(brain, "setup fixture did not spawn");
    if (!brain) {
        return;
    }
    const entity cluster = zox_get_ordered_children(world, brain).value[1];
    zox_defer_begin();
    const byte budget = neural_set_schedule_budget(world, brain, 1);
    const byte scheduled = neural_schedule_cluster(world, cluster, policy);
    const byte trained = neural_enable_plasticity(world, cluster, plastic, 1);
    const entity spawned = spawn_neural_brain(world, groups, 2, ends, 2, edges, 1);
    zox_defer_end();
    zox_tst_check(!budget && !scheduled && !trained && !spawned &&
        !zox_has(brain, NeuralSchedule) && !zox_has(cluster, NeuralClusterSchedule) &&
        !zox_has(cluster, NeuralTraces) && !zox_has(brain, NeuralGradients),
        "deferred setup changed the brain or spawned an incomplete graph");
    zox_tst_check(neural_set_schedule_budget(world, brain, 1) && neural_schedule_cluster(world, cluster, policy) &&
        neural_enable_plasticity(world, cluster, plastic, 1) && neural_evaluate(world, brain),
        "immediate setup or evaluation failed");
}
