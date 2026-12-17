void model_wfc_feature_properties_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        set_wfc_feature_defaults(world, it->entities[i]);
    }
}

// Queue either WFC node on the model. Its graph waits while the worker runs.
static byte model_wfc_start(ecs* world, entity node, entity model) {
    if (!zox_has(node, ModelWfcNode) && !zox_has(node, ModelWfc2Node)) {
        return 0;
    }
    zox_add(model, GenerateWfc);
    return 1;
}
