// a body's build (BodyBuild): its muscle and fat, 0 to 1; a character's from its seed, in its kind's range
//  (BodyBuildRange, the game's data: a guard's muscular), saved with it
//  - a realm's part (a chest, hips, a limb) has a model per build (part_builds_spawn): one graph, its lobes' places and
//    sizes graph variables ("at0", "lobe0" on) each model's run sets its own of, worked out by its shape (limb.c,
//    hips.c, chest.c) from its blueprint size, across about 0.7 to 1.4 times its widths (body_build_reach)
//  - a part's lobes start at 0 across (its voxels' bounds its size: a body centres it by them), its heights kept
//  - a body's part is the model nearest its build (part_build_model); clothes over it stretched across with it
//    (chunks3's combine_over_size)
#define body_builds_max 16
#define body_lobes_max 4
#define body_build_middle ((float2) { 0.5f, 0.5f })     // an average build: realm parts' first, clothes fitted to it
#define body_build_reach 1.4f       // a part's widest build, its blueprint size's times: its blueprint is that wide
#define body_build_range_any ((float4) { 0, 1, 0, 1 })
static const char* body_lobe_sizes[body_lobes_max] = { "lobe0", "lobe1", "lobe2", "lobe3" };
static const char* body_lobe_places[body_lobes_max] = { "at0", "at1", "at2", "at3" };

// a character's build from its seed, in a range (muscle x to y, fat z to w)
static inline float2 body_build_from_seed(uint seed, float4 range) {
    return (float2) { seed_rangef(seed * 7u + 1, range.x, range.y), seed_rangef(seed * 13u + 5, range.z, range.w) };
}

// a part's shape for its builds: its blueprint size (an average build's), a limb's taper, and how much muscle (x) and
//  fat (y) show on it (the game's data: a thigh's fat more than a calf's)
typedef struct {
    byte3 nsize;
    float taper;
    float2 weight;
} part_shape;

// a part's lobes at a build (limb_lobes): their centres and sizes, how many
typedef byte (*part_lobes)(part_shape shape, float2 build, byte3* centres, byte3* sizes);

// a part's blueprint bounds: its widest build's (body_build_reach across, inside the graph's)
static inline byte3 part_build_bounds(byte3 nsize) {
    const int most = octree_size(nodegraph_max_depth);
    return (byte3) { (byte) int_min(most, (int) (nsize.x * body_build_reach)), nsize.y,
        (byte) int_min(most, (int) (nsize.z * body_build_reach)) };
}

// a size across (x and z) times its blueprint's, its height kept, at least a voxel, no wider than its bounds
static inline byte3 body_lobe_scale(byte3 nsize, byte height, float x, float z) {
    const byte3 most = part_build_bounds(nsize);
    return (byte3) { (byte) int_clamp((int) lroundf(nsize.x * x), 1, most.x), height,
        (byte) int_clamp((int) lroundf(nsize.z * z), 1, most.z) };
}

// a part's lobes, placed and sized by graph variables (body_lobe_places, body_lobe_sizes, their defaults the first
//  build's) each model's run may set its own of: lobe i a create shape node's box filled as shapes[i] (a realm's
//  ellipsoid, cylinder or cone; 0 an ellipsoid)
entity spawn_blueprint_build_lobes(ecs* world, const char* name, color skin_color, const entity* shapes, byte depth,
    const byte3* centres, const byte3* sizes, byte count)
{
    const entity first = spawn_node_model_colors(world, skin_color, 1);
    const entity graph = spawn_model_graph(world, 0, name, first);
    entity previous = first;
    for (byte i = 0; i < count && i < body_lobes_max; i++) {
        const entity place = spawn_node_variable(world, graph, body_lobe_places[i]);
        zox_setv(place, Byte3Value, centres[i]);
        const entity size = spawn_node_variable(world, graph, body_lobe_sizes[i]);
        zox_setv(size, Byte3Value, sizes[i]);
        const entity shape = spawn_node_model(world, prefab_node_model, zox_id(ModelShapeNode));
        spawn_node_input(world, shape, zox_id(PinPosition), place, 0);
        spawn_node_input(world, shape, zox_id(PinSize), size, 0);
        const entity fill = spawn_node_model(world, prefab_node_model, zox_id(ModelFillNode));
        zox_setv(fill, NodeVoxel, 1);
        zox_setv(fill, NodeDepth, depth);
        if (shapes[i]) {
            zox_link(world, fill, Shape3InputLink, shapes[i]);
        }
        spawn_node_input(world, fill, zox_id(PinShape), spawn_node_output(world, shape, zox_id(PinShape)), 0);
        previous = node_chain(world, node_chain(world, previous, shape), fill);
    }
    node_chain(world, previous, spawn_node_model_end(world));
    return graph;
}

// a realm part's model at each build after its first (its item's, its graph's own lobes, builds[0]'s): its graph run
//  with the build's lobes (its shape's, lobes_of); its group holds the first's build, the rest their own
void part_builds_spawn(ecs* world, entity2 part, entity graph, byte depth, lint seed, const float2* builds, byte count,
    part_shape shape, part_lobes lobes_of)
{
    zox_setv(part.y, BodyBuild, builds[0]);
    for (byte i = 1; i < count && i < body_builds_max; i++) {
        const entity model = spawn_model_lods_generated(world, part.y, zox_get_name(part.y), 0, part_model_fill, depth,
            seed + i * 1209);
        byte3 centres[body_lobes_max], sizes[body_lobes_max];
        const byte lobes = lobes_of(shape, builds[i], centres, sizes);
        for (byte j = 0; j < lobes; j++) {
            model_run_set(world, model, graph, body_lobe_places[j], zox_id(Byte3Value), (StackData) { .b3 = centres[j] });
            model_run_set(world, model, graph, body_lobe_sizes[j], zox_id(Byte3Value), (StackData) { .b3 = sizes[j] });
        }
        model_graph_run(world, graph, model);
        zox_setv(model, BodyBuild, builds[i]);
    }
}

// a part's models by build (part_builds_spawn): model's group's, 0 if it has none
static inline uint part_build_models(ecs* world, entity model, entity* models, float2* builds) {
    const entity group = zox_valid(model) ? zox_get_parent(world, model) : 0;
    if (!zox_valid(group) || !zox_has(group, BodyBuild)) {
        return 0;
    }
    const uint count = zox_get_children_by_id(world, group, models, body_builds_max, zox_id(Model));
    for (uint i = 0; i < count; i++) {
        builds[i] = zox_has(models[i], BodyBuild) ? zox_getv(models[i], BodyBuild) : zox_getv(group, BodyBuild);
    }
    return count;
}

// a part's model nearest a build, model itself if it has no builds (or build x is below 0: none, its first)
entity part_build_model(ecs* world, entity model, float2 build) {
    entity models[body_builds_max];
    float2 builds[body_builds_max];
    const uint count = build.x < 0 ? 0 : part_build_models(world, model, models, builds);
    entity best = model;
    float nearest = 8;
    for (uint i = 0; i < count; i++) {
        const float distance = float2_distance(builds[i], build);
        if (distance < nearest) {
            nearest = distance;
            best = models[i];
        }
    }
    return best;
}

// any of a part's build models still generating (its body waits for them all), else model
byte part_builds_generating(ecs* world, entity model) {
    entity models[body_builds_max];
    float2 builds[body_builds_max];
    const uint count = part_build_models(world, model, models, builds);
    for (uint i = 0; i < count; i++) {
        if (zox_has(models[i], Generating)) {
            return 1;
        }
    }
    return zox_valid(model) && zox_has(model, Generating);
}
