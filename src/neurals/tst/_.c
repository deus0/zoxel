static void neural_reward_check(ecs* world) {
    const byte dna[] = { 1, 128, 128 };
    const entity genome = spawn_genome(world, dna, sizeof(dna));
    const entity brain = spawn_binary_brain(world, genome);
    const entity sibling = spawn_binary_brain(world, genome);
    zox_tst_check(brain && sibling, "binary brain creation failed");
    if (!brain || !sibling) {
        return;
    }
    const float sensors[] = { 1, -0.5f };
    const float probability = binary_brain_probability(world, brain, sensors);
    zox_tst_check(probability == 0.5f, "neutral weights should give equal odds");
    binary_brain_reinforce(world, brain, sensors, 1, probability, 1, 0.5f);
    const NeuralConnections* edges = zox_get(brain, NeuralConnections);
    zox_tst_check(edges->weights[0] == 0.25f &&
        edges->weights[1] == -0.125f, "incorrect policy gradient");
    zox_tst_check(fabsf(binary_brain_probability(world, brain, sensors) - 0.5774954f) < 0.000001f,
        "policy probability did not use trained weights");
    zox_tst_check(zox_get_link(world, brain, GenomeLink) == genome &&
        zox_get(genome, Genome)->value[1] == 128 &&
        binary_brain_probability(world, sibling, sensors) == 0.5f, "birth weights changed");
    binary_brain_reinforce(world, brain, sensors, 0, 0.5f, 0, 0.5f);
    zox_tst_check(edges->weights[0] == 0.25f, "neutral outcome changed weight");
    binary_brain_reinforce(world, brain, sensors, 1, 0.5f, -1, 0.5f);
    zox_tst_check(edges->weights[0] == 0, "penalty failed to reverse update");
    zox_delete(brain);
    zox_tst_check(zox_valid(genome) && zox_valid(sibling), "shared genome ownership");
}

static void neural_avoidance_check(ecs* world) {
    enum { population = 12, rounds = 96 };
    entity brains[population];
    uint rng = 1741;
    for (int i = 0; i < population; i++) {
        const byte dna[] = { 1, 120 + i, 136 - i };
        brains[i] = spawn_binary_brain(world, spawn_genome(world, dna, sizeof(dna)));
    }
    // Each step starts at the fork. One lane is blocked one cell ahead.
    // The action moves into a lane, and the resulting collision supplies feedback.
    for (int step = 0; step < rounds; step++) {
        const int blocked = step % 2;
        const float sensors[] = { blocked == 0, blocked == 1 };
        for (int i = 0; i < population; i++) {
            const float right = binary_brain_probability(world, brains[i], sensors);
            rng = rng * 1664525u + 1013904223u;
            const byte lane = (rng >> 8) * (1.0f / 16777216.0f) < right;
            const float reward = lane == blocked ? -1 : 1;
            binary_brain_reinforce(world, brains[i], sensors, lane, right, reward, 0.4f);
        }
    }
    for (int i = 0; i < population; i++) {
        const float left_blocked[] = { 1, 0 };
        const float right_blocked[] = { 0, 1 };
        zox_tst_check(binary_brain_probability(world, brains[i], left_blocked) > 0.85f &&
            binary_brain_probability(world, brains[i], right_blocked) < 0.15f,
            "individual %i did not learn both clear lanes", i);
    }
}

#include "hybrid.c"
#include "learning.c"
#include "memory.c"
#include "modulation.c"
#include "schedule.c"
#include "benchmark.c"
#include "attention.c"
#include "growth.c"
#include "population.c"
#include "setup.c"
#include "activation.c"

static byte neural_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tsts_neurals(void) {
    zox_tst_add("neural_reward", neural_ready, neural_reward_check, 15);
    zox_tst_add("neural_avoidance", neural_ready, neural_avoidance_check, 15);
    zox_tst_add("neural_hybrid", neural_ready, neural_hybrid_check, 15);
    zox_tst_add("neural_actions", neural_ready, neural_actions_check, 15);
    zox_tst_add("neural_credit", neural_ready, neural_credit_check, 15);
    zox_tst_add("neural_competing", neural_ready, neural_competing_check, 15);
    zox_tst_add("neural_modulation", neural_ready, neural_modulation_check, 15);
    zox_tst_add("neural_modulated_memory", neural_ready, neural_modulated_memory_check, 15);
    zox_tst_add("neural_modulated_reward", neural_ready, neural_modulated_reward_check, 15);
    zox_tst_add("neural_context", neural_ready, neural_context_check, 15);
    zox_tst_add("neural_cluster_states", neural_ready, neural_cluster_states_check, 15);
    zox_tst_add("neural_budget", neural_ready, neural_budget_check, 15);
    zox_tst_add("neural_selective_attention", neural_ready, neural_selective_attention_check, 15);
    zox_tst_add("neural_dormant_memory", neural_ready, neural_dormant_memory_check, 15);
    zox_tst_add("neural_scheduled_learning", neural_ready, neural_scheduled_learning_check, 15);
    zox_tst_add("neural_edits", neural_ready, neural_edits_check, 15);
    zox_tst_add("neural_pruning", neural_ready, neural_pruning_check, 15);
    zox_tst_add("neural_growing_policy", neural_ready, neural_growing_policy_check, 15);
    zox_tst_add("neural_growth_seed", neural_ready, neural_growth_seed_check, 15);
    zox_tst_add("neural_growth_cleanup", neural_ready, neural_growth_cleanup_check, 15);
    zox_tst_add("neural_shared_buffers", neural_ready, neural_shared_buffers_check, 15);
    zox_tst_add("neural_setup", neural_ready, neural_setup_check, 15);
    zox_tst_add("neural_recurrence", neural_ready, neural_recurrence_check, 15);
    zox_tst_add("neural_persistence", neural_ready, neural_persistence_check, 15);
    zox_tst_add("neural_delayed_cue", neural_ready, neural_delayed_cue_check, 15);
    zox_tst_add("neural_cleanup", neural_ready, neural_cleanup_check, 15);
    zox_tst_add("neural_activation_gradient", neural_ready, neural_activation_gradient_check, 15);
    zox_tst_add("neural_activation_edit", neural_ready, neural_activation_edit_check, 15);
    zox_tst_add("neural_activation_binary", neural_ready, neural_activation_binary_check, 15);
    zox_tst_add("neural_numeric", neural_ready, neural_numeric_check, 15);
    zox_tst_add("neural_invalid_tick", neural_ready, neural_invalid_tick_check, 15);
    zox_tst_add("neural_xor", neural_ready, neural_xor_check, 15);
    zox_tst_add("neural_benchmark_hybrid", neural_ready, neural_benchmark_hybrid, 60);
    zox_tst_add("neural_benchmark_individual", neural_ready, neural_benchmark_individual, 60);
    zox_tst_add("neural_benchmark_learning", neural_ready, neural_benchmark_learning, 60);
    zox_tst_set_perf("neural_benchmark_learning");
    zox_tst_add("neural_benchmark_recurrent", neural_ready, neural_benchmark_recurrent, 60);
    zox_tst_set_perf("neural_benchmark_recurrent");
    zox_tst_add("neural_benchmark_regulation_control", neural_ready, neural_benchmark_regulation_control, 60);
    zox_tst_add("neural_benchmark_modulation", neural_ready, neural_benchmark_modulation, 60);
    zox_tst_set_perf("neural_benchmark_regulation_control");
    zox_tst_set_perf("neural_benchmark_modulation");
    zox_tst_add("neural_benchmark_attention", neural_ready, neural_benchmark_attention, 60);
    zox_tst_add("neural_benchmark_attention_control", neural_ready, neural_benchmark_attention_control, 60);
    zox_tst_set_perf("neural_benchmark_attention");
    zox_tst_set_perf("neural_benchmark_attention_control");
    zox_tst_add("neural_benchmark_growth", neural_ready, neural_benchmark_growth, 60);
    zox_tst_add("neural_benchmark_growth_control", neural_ready, neural_benchmark_growth_control, 60);
    zox_tst_set_perf("neural_benchmark_growth");
    zox_tst_set_perf("neural_benchmark_growth_control");
    zox_tst_add("neural_benchmark_population", neural_ready, neural_population_check, 180);
    zox_tst_set_perf("neural_benchmark_population");
    zox_tst_add("neural_benchmark_population_nonlinear", neural_ready, neural_population_nonlinear_check, 180);
    zox_tst_set_perf("neural_benchmark_population_nonlinear");
    zox_tst_set_perf("neural_benchmark_hybrid");
    zox_tst_set_perf("neural_benchmark_individual");
}
