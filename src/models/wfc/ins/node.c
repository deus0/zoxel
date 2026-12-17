static void set_wfc_feature_defaults(ecs* world, entity node) {
    if (!zox_has(node, WfcAutoFeatures)) zox_setv(node, WfcAutoFeatures, 0);
    if (!zox_has(node, WfcFeatureStrength)) zox_setv(node, WfcFeatureStrength, 65);
    if (!zox_has(node, WfcFeatureScale)) zox_setv(node, WfcFeatureScale, 3);
    if (!zox_has(node, WfcFeatureSensitivity)) zox_setv(node, WfcFeatureSensitivity, 55);
    if (!zox_has(node, WfcAnchorStrength)) zox_setv(node, WfcAnchorStrength, 65);
    if (!zox_has(node, WfcVariationStrength)) zox_setv(node, WfcVariationStrength, 35);
    if (!zox_has(node, WfcHierarchy)) zox_setv(node, WfcHierarchy, 0);
    if (!zox_has(node, WfcHierarchyLevels)) zox_setv(node, WfcHierarchyLevels, 2);
    if (!zox_has(node, WfcPatternScale)) zox_setv(node, WfcPatternScale, 2);
    if (!zox_has(node, WfcStructureStrength)) zox_setv(node, WfcStructureStrength, 75);
}

static void spawn_wfc_shape_inputs(ecs* world, entity node, entity guide) {
    spawn_node_input(world, node, zox_id(PinShape), guide, 0);
    spawn_node_input(world, node, zox_id(PinWfcContain), 0, 0);
    spawn_node_input(world, node, zox_id(PinCutout), 0, 0);
    spawn_node_input(world, node, zox_id(PinWfcFill), 0, 0);
}

// a wfc node: a new model made from its "source" input's patches in a box (model voxels), rules wfc_rule_*
static entity spawn_node_model_wfc(ecs* world, byte3 box, ushort rules) {
    zox_instance(prefab_node_model);
    zox_name("node_model_wfc");
    set_model_node_kind(world, e, zox_id(ModelWfcNode));
    zox_setv(e, Shape3Size, box);
    zox_setv(e, WfcRules, rules);
    set_wfc_feature_defaults(world, e);
    spawn_wfc_shape_inputs(world, e, 0);
    return e;
}

// a blueprint of new models like source: each variant its own box (a ratio of source's, the size node) and patches
//  - more nodes (colours, eyes) go between the wfc and the end
//  - mutation: its colours' (spawn_node_model_mutate), none if zero
entity spawn_model_nodegraph_wfc(ecs* world, entity parent, entity source, ushort rules, float3 size_min, float3 size_max,
    float3 mutation)
{
    const int3 source_size = zox_getv(source, ChunkSize);
    const byte3 box = int3_to_byte3(source_size);
    entity root_node = spawn_node_model_size(world, size_min, size_max);
    entity wfc_node = spawn_node_model_wfc(world, box, rules);
    new_link_single_node(world, root_node, wfc_node);
    entity last = wfc_node;
    if (mutation.x || mutation.y || mutation.z) {
        const entity mutate_node = spawn_node_model_mutate(world, mutation);
        new_link_single_node(world, last, mutate_node);
        last = mutate_node;
    }
    entity end_node = spawn_node_model_end(world);
    new_link_single_node(world, last, end_node);
    const entity graph = spawn_model_graph(world, parent, "wfc", root_node);
    // its source a graph variable (a model, ValueLink), wired to the wfc node's "source" input
    const entity source_variable = spawn_node_variable(world, graph, "source");
    zox_link(world, source_variable, ValueLink, source);
    wire_node_input(world, wfc_node, zox_id(PinSource), source_variable);
    return graph;
}

// Two model variables can be wired independently, including when spawning the graph in a system.
static entity spawn_node_model_wfc2(ecs* world, entity source_variable, entity detail_variable, entity mode_variable, entity guide_variable, ushort rules) {
    zox_instance(prefab_node_model);
    zox_name("node_model_wfc2");
    set_model_node_kind(world, e, zox_id(ModelWfc2Node));
    zox_setv(e, WfcRules, rules);
    set_wfc_feature_defaults(world, e);
    spawn_node_input(world, e, zox_id(PinSource), source_variable, 0);
    spawn_node_input(world, e, zox_id(PinDetail), detail_variable, 0);
    const entity mode = spawn_node_input(world, e, zox_id(PinWfcMode), mode_variable, 0);
    if (!mode_variable) {
        zox_setv(mode, ByteValue, wfc2_blend);
    }
    spawn_wfc_shape_inputs(world, e, guide_variable);
    return e;
}

entity spawn_model_nodegraph_wfc2_guided(ecs* world, entity parent, const char* name, entity source, entity detail, byte mode, ushort rules,
    byte3 detail_start, byte3 detail_size, entity guide)
{
    const entity graph = spawn_model_graph(world, parent, name, 0);
    const entity source_variable = spawn_node_variable(world, graph, "source");
    const entity detail_variable = spawn_node_variable(world, graph, "detail");
    if (source) zox_link(world, source_variable, ValueLink, source);
    if (detail) zox_link(world, detail_variable, ValueLink, detail);
    const entity mode_variable = spawn_node_variable(world, graph, "mode");
    zox_setv(mode_variable, ByteValue, mode);
    entity guide_variable = 0;
    if (guide) {
        guide_variable = spawn_node_variable(world, graph, "guide");
        zox_link(world, guide_variable, ValueLink, guide);
    }
    const entity node = spawn_node_model_wfc2(world, source_variable, detail_variable, mode_variable, guide_variable, rules);
    zox_setv(node, Shape3Position, detail_start);
    zox_setv(node, Shape3Size, detail_size);
    new_link_single_node(world, node, spawn_node_model_end(world));
    new_link_single_node(world, graph, node);
    return graph;
}


entity spawn_model_nodegraph_wfc2(ecs* world, entity parent, const char* name, entity source, entity detail, byte mode, ushort rules,
    byte3 detail_start, byte3 detail_size)
{
    return spawn_model_nodegraph_wfc2_guided(world, parent, name, source, detail, mode, rules, detail_start, detail_size, 0);
}
