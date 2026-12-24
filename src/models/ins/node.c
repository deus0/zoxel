// a model graph: a NodeGraph root (nodes/fun/graph.c) started at first, owned by parent (a realm, a holder; 0 for its
//  caller to parent, as spawn_realm_blueprint_item does), so the editor opens it and it can hold variables
//  - its "size" variable (Byte3Value): a process's box from its size node, nodes scale their shapes to it (zero: unscaled)
entity spawn_model_graph(ecs* world, entity parent, const char* name, entity first) {
    const entity graph = spawn_nodegraph(world, parent, name);
    zox_add(graph, ModelGraph);
    const entity size = spawn_node_variable(world, graph, "size");
    zox_setv(size, Byte3Value, byte3_zero);
    if (first) {
        new_link_single_node(world, graph, first);
    }
    return graph;
}

// an empty model graph, no parent (node_graph_spawn_new: an editor's New > Graph), its size variable
entity spawn_model_graph_new(ecs* world, const char* name) {
    return spawn_model_graph(world, 0, name, 0);
}

// a model node's kind (its tag, ModelFillNode) and name (ZoxName) for the editor's graph view, from the tag's:
//  ModelFillShapeNode is "fill shape"
void set_model_node_kind(ecs* world, entity e, entity kind) {
    zox_add_id(e, kind);
    const char* tag = zox_get_name(kind);
    char name[32];
    int length = 0;
    for (int i = 5; tag[i] && length < (int) sizeof(name) - 2; i++) {    // past "Model"
        if (!strcmp(tag + i, "Node")) {
            break;
        }
        if (tag[i] >= 'A' && tag[i] <= 'Z') {
            if (length) {
                name[length++] = ' ';
            }
            name[length++] = tag[i] - 'A' + 'a';
        } else {
            name[length++] = tag[i];
        }
    }
    name[length] = 0;
    set_ZoxName(world, e, name);
}

entity spawn_node_model(
    ecs* world,
    entity prefab,
    entity kind)
{
    zox_instance(prefab);
    zox_name("node_model");
    set_model_node_kind(world, e, kind);
    return e;
}

// a node of type on its own box: it's a box shape itself (Shape3), its "shape" input referencing it (a pin holding its
//  own value: rewire it to a shape node's output or a graph variable with wire_node_input); itself, not a shape of its
//  own: an entity less a node (a game's graphs have hundreds)
entity spawn_node_model_at(
    ecs* world,
    entity prefab,
    entity kind,
    byte3 position,
    byte3 size,
    byte voxel)
{
    zox_instance(prefab);
    zox_name("node_modelt");
    set_model_node_kind(world, e, kind);
    zox_set(e, NodeVoxel, { voxel });
    zox_add(e, Shape3);
    zox_setv(e, Shape3Position, position);
    zox_setv(e, Shape3Size, size);
    spawn_node_input(world, e, zox_id(PinShape), 0, e);
    return e;
}

entity spawn_node_model_fit(ecs* world, entity kind, entity shape, byte3 position, byte3 size, byte voxel, byte depth) {
    const entity e = spawn_node_model_at(world, prefab_node_model, kind, position, size, voxel);
    zox_setv(e, NodeDepth, depth);
    if (shape) {
        zox_link(world, e, Shape3InputLink, shape);
    }
    return e;
}

// a node of type on a shape it doesn't own (a union, a scaled output, a shape node's): its "shape" input
static entity spawn_node_model_on(ecs* world, entity kind, entity shape, byte voxel, byte depth) {
    zox_instance(prefab_node_model);
    zox_name("node_model");
    set_model_node_kind(world, e, kind);
    zox_setv(e, NodeVoxel, voxel);
    zox_setv(e, NodeDepth, depth);
    spawn_node_input(world, e, zox_id(PinShape), 0, shape);
    return e;
}

entity spawn_node_model_fill_shape(ecs* world, entity shape, byte voxel, byte depth) {
    return spawn_node_model_on(world, zox_id(ModelFillShapeNode), shape, voxel, depth);
}

// fills its outer "shape" into MaskOctree, cuts its "cutout"
entity spawn_node_model_hollow_shape(ecs* world, entity shape, entity cutout, byte depth) {
    const entity e = spawn_node_model_on(world, zox_id(ModelHollowNode), shape, 0, depth);
    spawn_node_input(world, e, zox_id(PinCutout), 0, cutout);
    return e;
}

// a create shape node, a quarter of a blueprint a side: the graph editor's "shape3" (add_node_kind)
entity spawn_node_model_shape_default(ecs* world);

// a create shape node: a box from its "position" and "size" inputs (their own values: wire them to graph variables to
//  set them per graph or per process), out of its "shape" output, for fill nodes' "shape" inputs (wire_node_input)
entity spawn_node_model_shape(ecs* world, byte3 position, byte3 size) {
    zox_instance(prefab_node_model);
    zox_name("node_model_shape");
    set_model_node_kind(world, e, zox_id(ModelShapeNode));
    const entity at = spawn_node_input(world, e, zox_id(PinPosition), 0, 0);    // locals: zox_setv uses its entity more than once
    zox_setv(at, Byte3Value, position);
    const entity extent = spawn_node_input(world, e, zox_id(PinSize), 0, 0);
    zox_setv(extent, Byte3Value, size);
    spawn_node_output(world, e, zox_id(PinShape));
    return e;
}

entity spawn_node_model_size(
    ecs* world,
    float3 min,
    float3 max)
{
    zox_instance(prefab_node_model);
    zox_name("node_model_size");
    set_model_node_kind(world, e, zox_id(ModelSizeNode));
    float6 bounds = {
        .x = min.x, .y = max.x,
        .z = min.y, .w = max.y,
        .u = min.z, .v = max.z
    };
    zox_setv(e, ModelRatio, bounds);
    return e;
}

entity spawn_node_model_end(ecs* world) {
    return spawn_node_model(
        world,
        prefab_node_model,
        zox_id(ModelEndNode));
}


// a sprinkle (dots on the surface) or speckle (spots painted in it) node: count dots of voxel in a box,
//  each a voxel at dot_depth (0: the model's)
//  (position, size: from the corner, blueprint voxels), see voctree_sprinkle
entity spawn_node_model_sprinkle(
    ecs* world,
    entity kind,
    byte voxel,
    byte count,
    byte dot_depth,
    byte3 position,
    byte3 size)
{
    entity e = spawn_node_model_at(world, prefab_node_model, kind, position, size, voxel);
    zox_name("node_model_sprinkle");
    zox_setv(e, Count, count);
    zox_setv(e, NodeDepth, dot_depth);  // a dot is one voxel at this depth
    return e;
}

// a stripes node: count upright stripes of voxel down the front of a box (from the corner, blueprint voxels)
entity spawn_node_model_stripes(ecs* world, byte voxel, byte count, byte3 position, byte3 size) {
    const entity e = spawn_node_model_at(world, prefab_node_model, zox_id(ModelStripesNode), position, size, voxel);
    zox_setv(e, Count, count);
    return e;
}

static entity spawn_node_model_stripes_default(ecs* world) {
    return spawn_node_model_stripes(world, 2, 2, byte3_zero, byte3_single(octree_size(nodegraph_max_depth)));
}

entity spawn_node_model_shape_default(ecs* world) {
    return spawn_node_model_shape(world, byte3_zero, byte3_single(octree_size(nodegraph_max_depth) / 4));
}

static entity spawn_node_model_fill_default(ecs* world) {
    const byte3 size = byte3_single(octree_size(nodegraph_max_depth) / 2);
    return spawn_node_model_at(world, prefab_node_model, zox_id(ModelFillNode), size, size, 1);
}

// a mutate node: the model's colours mutated by its seed, range: hue turn (degrees), saturation added, value change
static entity spawn_node_model_mutate(ecs* world, float3 range) {
    zox_instance(prefab_node_model);
    zox_name("node_model_mutate");
    set_model_node_kind(world, e, zox_id(ModelMutateNode));
    zox_setv(e, ColorMutation, range);
    return e;
}

// a scatter node: PinA "voxel" by PinB "chance" (a percent) in each voxel, both its own ByteValues (or wired to
//  variables: wire_node_input)
entity spawn_node_model_scatter(ecs* world, byte voxel, byte chance) {
    zox_instance(prefab_node_model);
    zox_name("node_model_scatter");
    set_model_node_kind(world, e, zox_id(ModelScatterNode));
    const entity v = spawn_node_input_named(world, e, zox_id(PinA), "voxel", 0, 0);    // locals: zox_setv uses its entity more than once
    zox_setv(v, ByteValue, voxel);
    const entity c = spawn_node_input_named(world, e, zox_id(PinB), "chance", 0, 0);
    zox_setv(c, ByteValue, chance);
    return e;
}

entity spawn_node_model_scatter_default(ecs* world) {
    return spawn_node_model_scatter(world, 1, 50);
}
