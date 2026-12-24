// model graphs run by their stacks (nodes/fun/stack.c): a model's run (ModelRun, ins/process.c) its graph's nodes in
//  order, each a step on its voxels and colours with its run's state (its seed, size, palette, shapes), no process
//  - a wfc step waits for its wfc (GenerateWfc, wfc/sys/worker.c: worker threads), the run going on from the next after
//  - a preview's (StackSnapshots: eve/snapshot.c) each step snapshotted as it finishes, none otherwise
// seconds a frame running them, the rest go on next frame; debug builds (-O0) run many times slower
//  - a realm's load (tst menu_flow, 2026-12-14): 232 runs, about 1 ms each in release (5 at -O0), done in 50 frames
#ifdef zox_debug
#define model_stack_budget 0.03
#else
#define model_stack_budget 0.004
#endif

static byte model_stack_over() {
    static double frame = -1, began = 0;
    return stack_budget_over(model_stack_budget, &frame, &began);
}

static inline byte model_fill_node(ecs* world, entity node) {
    return zox_has(node, ModelFillNode) || zox_has(node, ModelBoxNode) || zox_has(node, ModelHollowNode) ||
        zox_has(node, ModelFillShapeNode);
}

static byte model_step(ecs* world, ModelRun* run, const StackRun* s, entity vox);

// a repeat: its target's step its count times (nodes' node_repeat_target); a target that waits (a wfc) isn't repeated
static byte model_repeat_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    StackStep target;
    const byte count = node_repeat_target(s, &target);
    StackRun round = *s;
    round.step = &target;
    for (byte i = 0; i < count; i++) {
        if (model_step(world, run, &round, vox)) {
            zox_loge("[repeat] [%s]'s target waits: it isn't repeated", zox_getn(s->step->node));
            return 1;
        }
    }
    return 0;
}

// one step on run's model; 1 if it waits (a wfc)
static byte model_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    if (zox_has(node, NodeRepeat)) {
        return model_repeat_step(world, run, s, vox);
    }
    if (model_fill_node(world, node)) {
        model_fill_step(world, run, s, vox);
    } else if (zox_has(node, ModelPaintNode) || zox_has(node, ModelSprinkleNode) || zox_has(node, ModelSpeckleNode) ||
        zox_has(node, ModelStripesNode))
    {
        model_paint_step(world, run, s, vox);
    } else if (zox_has(node, ModelScatterNode)) {
        model_scatter_step(world, run, s, vox);
    } else if (zox_has(node, ModelColorsNode)) {
        model_colors_step(world, run, node, vox);
    } else if (zox_has(node, ModelSizeNode)) {
        model_size_step(world, run, node, vox);
    } else if (zox_has(node, ModelShapeNode)) {
        model_shape_step(world, s);
    } else if (zox_has(node, ModelMutateNode)) {
        model_mutate_step(world, node, vox);
    } else if (zox_has(node, ModelTracesNode)) {
        model_traces_step(world, node, vox);
    } else if (zox_has(node, ModelLedsNode)) {
        model_leds_step(world, node, vox);
    } else if (zox_has(node, ModelRuneNode)) {
        model_rune_step(world, node, vox);
    } else if (block_node(world, node)) {
        model_block_step(world, run, s, vox);
    } else if (block_pattern_node(world, node)) {
        model_block_pattern_step(world, run, node, vox);
    } else if (zox_has(node, ModelSurfaceNode)) {
        model_surface_step(world, run, s, vox);
    } else if (zox_has(node, ModelEndNode)) {
        model_end_step(world, node, vox);
    } else {
        return model_wfc_start(world, node, vox);
    }
    return 0;
}

// model's run's steps from its next till it ends (1), waits for a wfc, or the frame's budget is spent
static byte model_stack_run(ecs* world, entity model, ModelRun* run, const GraphStack* stack) {
    const byte snapshots = zox_has(model, StackSnapshots);
    if (!run->step && !run->waiting) {
        model_run_begin(world, model, run);
    }
    if (run->waiting) {
        run->waiting = 0;   // its wfc done
        if (snapshots) {
            spawn_model_snapshot(world, model, stack->steps[run->step - 1].node);
        }
    }
    while (run->step < stack->count) {
        if (model_stack_over()) {
            return 0;
        }
        const StackRun s = { world, &stack->steps[run->step++], NULL, 0, model, stack };
        if (model_step(world, run, &s, model)) {
            run->waiting = 1;
            return 0;
        }
        if (snapshots) {
            spawn_model_snapshot(world, model, s.step->node);
        }
    }
    return 1;
}

// models' runs, till the frame's budget: done, their run and Generating gone
void model_stack_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(ModelRun);
    for (int i = 0; i < it->count && !model_stack_over(); i++) {
        zox_sys_e();
        zox_sys_o(ModelRun, run);
        const byte valid = zox_valid(run->graph);
        if (valid && !zox_has(run->graph, GraphStack)) {
            continue;   // its stack added this frame
        }
        if (valid && !run->step && !run->waiting && model_run_link(world, e, run->graph)) {
            continue;   // its own values linked this frame
        }
        if (!valid || model_stack_run(world, e, run, graph_stack(world, run->graph))) {
            zox_remove(e, ModelRun);
            zox_remove(e, ModelRunShapes);
            zox_remove(e, Generating);
        }
    }
    zox_sys_on_end();
} zoxd_system(model_stack_system);
