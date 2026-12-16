enum {
    neural_max_priority = 31,
    neural_schedule_ranks = 2 * neural_max_priority + 1,
    neural_not_due = 255,
    neural_fair_period = 4,
};

// Configure during immediate ECS setup. A zero budget means unlimited.
byte neural_set_schedule_budget(ecs* world, entity brain, uint budget) {
    if (world != zox_world_of(world) || !zox_valid(brain) || !zox_has(brain, Brain)) {
        return 0;
    }
    const NeuralSchedule* current = zox_get(brain, NeuralSchedule);
    NeuralSchedule settings = current ? *current : (NeuralSchedule) { 0 };
    settings.budget = budget;
    zox_set_ptr(brain, NeuralSchedule, settings);
    return 1;
}

static entity neural_scheduled_child(ecs* world, ordered_children children, uint2* slot) {
    if (slot->y < (uint) children.length) {
        const entity child = children.value[slot->y];
        if (neural_child_slot(world, child, 1) == slot->x) {
            return child;
        }
    }
    // The compiled graph's topology is fixed. Repair the cached slot if an
    // unrelated child was inserted or removed, and tolerate deleted clusters.
    for (int i = 0; i < children.length; i++) {
        const entity child = children.value[i];
        if (neural_child_slot(world, child, 1) == slot->x) {
            slot->y = i;
            return child;
        }
    }
    slot->y = UINT_MAX;
    return 0;
}

byte neural_schedule_cluster(ecs* world, entity cluster, neural_cluster_policy policy) {
    if (world != zox_world_of(world) || !zox_valid(cluster) || !zox_has(cluster, NeuralCluster) ||
        !(policy.baseline >= 0 && policy.baseline <= 1) ||
        !(policy.sleep_threshold >= 0 && policy.sleep_threshold < policy.wake_threshold &&
            policy.wake_threshold <= policy.active_threshold && policy.active_threshold <= 1) ||
        !policy.active_period || policy.reduced_period < policy.active_period ||
        policy.priority > neural_max_priority) {
        return 0;
    }
    const entity brain = zox_get_parent(world, cluster);
    if (!zox_valid(brain) || !zox_has(brain, Brain)) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    uint2 slot = { neural_child_slot(world, cluster, 1), UINT_MAX };
    if (neural_scheduled_child(world, children, &slot) != cluster) {
        return 0;
    }
    if (!zox_has(brain, NeuralSchedule)) {
        neural_set_schedule_budget(world, brain, 0);
    }
    if (!zox_has(brain, NeuralScheduledClusters)) {
        zox_add(brain, NeuralScheduledClusters);
    }
    NeuralScheduledClusters* registry = zox_getm(brain, NeuralScheduledClusters);
    int i = 0;
    while (i < registry->length && registry->value[i].x != slot.x) {
        i++;
    }
    if (i == registry->length) {
        if (!add_to_NeuralScheduledClusters(registry, slot)) {
            return 0;
        }
    } else {
        registry->value[i] = slot;
    }
    NeuralClusterSchedule settings = {
        .baseline = policy.baseline, .sleep_threshold = policy.sleep_threshold, .wake_threshold = policy.wake_threshold,
        .active_threshold = policy.active_threshold, .active_period = policy.active_period,
        .reduced_period = policy.reduced_period, .priority = policy.priority, .rank = neural_not_due,
    };
    zox_set_ptr(cluster, NeuralClusterSchedule, settings);
    return 1;
}

static void neural_reset_cluster_schedule(NeuralClusterSchedule* state) {
    if (state) {
        state->elapsed = 0;
        state->activity = neural_cluster_dormant;
        state->rank = neural_not_due;
        state->evaluated = 0;
    }
}

static void neural_rank_cluster(NeuralClusterSchedule* state, float attention) {
    state->evaluated = 0;
    state->rank = neural_not_due;
    if (attention <= state->sleep_threshold ||
        (state->activity == neural_cluster_dormant && attention < state->wake_threshold)) {
        neural_reset_cluster_schedule(state);
        return;
    }
    const byte activity = attention >= state->active_threshold ? neural_cluster_active : neural_cluster_reduced;
    const uint16_t period = activity == neural_cluster_active ? state->active_period : state->reduced_period;
    if (state->activity == neural_cluster_dormant) {
        state->elapsed = period;
    } else if (state->elapsed < UINT16_MAX) {
        state->elapsed++;
    }
    state->activity = activity;
    if (state->elapsed >= period) {
        state->rank = state->priority + (byte) (attention * neural_max_priority);
    }
}

typedef struct {
    entity fair;
    byte cutoff;
    uint ties;
} neural_schedule_plan;

// Rank cluster descriptors before evaluating any nodes. The histogram selects
// the budget cutoff in linear time with no per-candidate heap storage.
static neural_schedule_plan neural_plan_clusters(ecs* world, ordered_children children,
    const NeuralScheduledClusters* registry, NeuralSchedule* schedule,
    const NeuralModulators* mods, const NeuralPrevious* previous)
{
    neural_schedule_plan plan = { .ties = UINT_MAX };
    uint ranks[neural_schedule_ranks] = { 0 };
    uint due = 0;
    entity first = 0;
    entity fair = 0;
    uint first_id = UINT_MAX;
    uint fair_id = UINT_MAX;
    const byte fairness = schedule->budget && schedule->phase == neural_fair_period - 1;
    schedule->phase = (schedule->phase + 1) % neural_fair_period;
    for (int i = 0; i < registry->length; i++) {
        uint2* slot = &registry->value[i];
        const entity e = neural_scheduled_child(world, children, slot);
        if (!e) {
            continue;
        }
        NeuralClusterSchedule* state = zox_getm(e, NeuralClusterSchedule);
        if (!state) {
            continue;
        }
        const uint id = slot->x;
        neural_modulation deltas = { 0 };
        if (mods) {
            neural_add_modulation(&deltas, mods, previous, 2u * id);
        }
        neural_rank_cluster(state, neural_mod_value(state->baseline,
            deltas.value[neural_mod_attention] + deltas.value[neural_mod_activity], 0, 1));
        if (state->rank != neural_not_due && schedule->budget) {
            ranks[state->rank]++;
            due++;
            if (fairness) {
                if (id < first_id) {
                    first = e;
                    first_id = id;
                }
                if (id >= schedule->cursor && id < fair_id) {
                    fair = e;
                    fair_id = id;
                }
            }
        }
    }
    if (!schedule->budget || due <= schedule->budget) {
        return plan;
    }
    uint remaining = schedule->budget;
    if (fairness) {
        const entity e = fair ? fair : first;
        plan.fair = e;
        schedule->cursor = (fair ? fair_id : first_id) + 1;
        ranks[zox_get(e, NeuralClusterSchedule)->rank]--;
        remaining--;
    }
    int cutoff = neural_schedule_ranks;
    while (remaining && cutoff > 0) {
        cutoff--;
        if (ranks[cutoff] >= remaining) {
            break;
        }
        remaining -= ranks[cutoff];
    }
    plan.cutoff = cutoff;
    plan.ties = remaining;
    return plan;
}

static byte neural_run_cluster(entity e, NeuralClusterSchedule* state, neural_schedule_plan* plan) {
    if (state->rank == neural_not_due) {
        return 0;
    }
    if (e != plan->fair && state->rank <= plan->cutoff) {
        if (state->rank < plan->cutoff || !plan->ties) {
            return 0;
        }
        plan->ties--;
    }
    state->evaluated = 1;
    state->elapsed = 0;
    return 1;
}
