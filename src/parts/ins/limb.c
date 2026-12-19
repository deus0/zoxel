// a part of skin coloured flesh filling its blueprint bounds (nsize): an ellipsoid, or a box (a finger's segment, its
//  ends flat where the next one joins)
// each part's skin varies a little from the body's, on purpose (mutations, a simulation's variation)
//  - clamped: a byte += ±15 wrapped round, a dark channel became ~250 and an arm went olive
//  - from the seed (the realm's body and the part), the same realm the same skins
static inline color flesh_skin(color skin_color, uint seed) {
    skin_color.r = (byte) int_clamp((int) skin_color.r + seed_range(seed, -15, 15), 0, 255);
    skin_color.g = (byte) int_clamp((int) skin_color.g + seed_range(seed + 1, -15, 15), 0, 255);
    skin_color.b = (byte) int_clamp((int) skin_color.b + seed_range(seed + 2, -15, 15), 0, 255);
    return skin_color;
}

static entity spawn_blueprint_flesh(ecs* world, byte3 nsize, byte depth, color skin_color, uint seed, byte box, entity shape) {
    entity e = spawn_node_model_colors(world, flesh_skin(skin_color, seed), 1);
    const entity e2 = spawn_node_model_fit(world, box ? zox_id(ModelBoxNode) : zox_id(ModelFillNode), shape,
        box ? byte3_zero : byte3_half(nsize), nsize, 1, depth);
    new_link_single_node(world, e, e2);
    // Finish Him!
    entity end_node = spawn_node_model_end(world);
    new_link_single_node(world, e2, end_node);
    return spawn_model_graph(world, 0, "limb", e);
}

entity spawn_blueprint_flesh_part(ecs* world, entity realm, byte3 nsize, byte depth, color skin_color, uint seed) {
    return spawn_blueprint_flesh(world, nsize, depth, skin_color, seed, 0, child_named(world, realm, zox_id(Shape3), "limb"));
}

// a part of one colour from overlapping round lobes (fills: centre ± size / 2), lobes[2i] a centre, lobes[2i + 1]
//  its size, shapes[i] its kind (a realm's ellipsoid, cylinder or cone definition; 0 an ellipsoid), in one piece
//  - its size is its voxels' bounds (its slots and clothes placed by it): one lobe on the one ellipsoid's centre and
//    size along each axis keeps them (centre and size round apart when scaled to the model, a lobe off centre lost a
//    voxel)
static entity spawn_blueprint_lobes(ecs* world, const char* name, color skin_color, const entity* shapes, byte depth,
    const byte3* lobes, byte count)
{
    const entity e = spawn_node_model_colors(world, skin_color, 1);
    entity previous = e;
    for (byte i = 0; i < count; i++) {
        const entity node = spawn_node_model_fit(world, zox_id(ModelFillNode), shapes[i], lobes[2 * i], lobes[2 * i + 1], 1, depth);
        new_link_single_node(world, previous, node);
        previous = node;
    }
    new_link_single_node(world, previous, spawn_node_model_end(world));
    return spawn_model_graph(world, 0, name, e);
}

// an upper lobe, the full width: up to the bounds' top, the one ellipsoid's, at any model depth (its centre raised an
//  even step, its size cut by twice that, so both halve evenly when the model is half the blueprint's size)
static inline void upper_lobe(byte3 nsize, byte3* centre, byte3* size) {
    const byte step = 2 * (nsize.y / 12);
    *centre = (byte3) { nsize.x / 2, nsize.y / 2 + step, nsize.z / 2 };
    *size = (byte3) { nsize.x, nsize.y - 2 * step, nsize.z };
}

// a limb's lobes at a build (its weight: how much its muscle and fat show): its muscle the upper lobe, 0.6 to 1.4
//  times its width; its column its taper of the width, thicker with fat (softer, the muscle shows less); lean, both
//  thin. Both centred on the wider, from 0 across
#define limb_lobes_count 2
byte limb_lobes(part_shape shape, float2 build, byte3* centres, byte3* sizes, byte capacity) {
    if (!part_lobes_fit("limb", limb_lobes_count, capacity)) {
        return 0;
    }
    const float muscle = build.x * shape.weight.x, fat = build.y * shape.weight.y;
    const float lobe = 0.62f + 0.45f * muscle + 0.3f * fat;
    const float column = shape.taper * (0.68f + 0.15f * muscle + 0.5f * fat);
    byte3 upper, upper_size;
    upper_lobe(shape.nsize, &upper, &upper_size);
    sizes[0] = body_lobe_scale(shape.nsize, upper_size.y, lobe, lobe);
    sizes[1] = body_lobe_scale(shape.nsize, shape.nsize.y, column, column);
    const byte cx = byte_max(sizes[0].x, sizes[1].x) / 2, cz = byte_max(sizes[0].z, sizes[1].z) / 2;
    centres[0] = (byte3) { cx, upper.y, cz };
    centres[1] = (byte3) { cx, shape.nsize.y / 2, cz };
    return limb_lobes_count;
}

// a limb's segment (thigh, calf, bicep, forearm), hanging from its top: a muscle over its upper two thirds, round a
//  column its full length, down to its flat ended joint (a knee, an ankle, an elbow, a wrist); its lobes at a build
//  (limb_lobes, its other builds' models part_builds_spawn)
entity spawn_blueprint_limb(ecs* world, entity realm, part_shape shape, byte depth, color skin_color, uint seed,
    float2 build)
{
    byte3 centres[limb_lobes_count], sizes[limb_lobes_count];
    limb_lobes(shape, build, centres, sizes, limb_lobes_count);
    const entity shapes[] = { child_named(world, realm, zox_id(Shape3), "limb"),
        child_named(world, realm, zox_id(Shape3), "cylinder") };
    return spawn_blueprint_build_lobes(world, "limb", flesh_skin(skin_color, seed), shapes, depth, centres, sizes, limb_lobes_count);
}

// a foot (its toes to +z): a sole its full length and width, a heel and instep behind its middle up into the ankle
entity spawn_blueprint_foot(ecs* world, entity realm, byte3 nsize, byte depth, color skin_color, uint seed) {
    const byte3 middle = byte3_half(nsize);
    const byte sole = (3 * nsize.y) / 8;
    const byte3 lobes[] = {
        { middle.x, sole, middle.z }, { nsize.x, 2 * sole, nsize.z },
        { middle.x, middle.y, (3 * nsize.z) / 8 }, { (3 * nsize.x) / 4, nsize.y, nsize.z / 2 },
    };
    const entity limb = child_named(world, realm, zox_id(Shape3), "limb");
    const entity shapes[] = { limb, limb };
    return spawn_blueprint_lobes(world, "limb", flesh_skin(skin_color, seed), shapes, depth, lobes, 2);
}

entity spawn_blueprint_flesh_box(ecs* world, byte3 nsize, byte depth, color skin_color, uint seed) {
    return spawn_blueprint_flesh(world, nsize, depth, skin_color, seed, 1, 0);
}

// a finger's segment: a box of flesh, its top row (its knuckle, where it joins the part above) a shade darker so the
//  joints read along a finger; its skin its palm's (seed the palm's)
entity spawn_blueprint_finger(ecs* world, byte3 nsize, byte depth, color skin_color, uint seed) {
    skin_color = flesh_skin(skin_color, seed);
    color knuckle = skin_color;
    knuckle.r = knuckle.r * 3 / 4;
    knuckle.g = knuckle.g * 3 / 4;
    knuckle.b = knuckle.b * 3 / 4;
    const entity e = spawn_node_model_colors(world, skin_color, 1);
    const entity e2 = spawn_node_model_colors(world, knuckle, 1);
    new_link_single_node(world, e, e2);
    const entity box = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode), byte3_zero, nsize, 1);
    zox_setv(box, NodeDepth, depth);
    new_link_single_node(world, e2, box);
    const entity row = spawn_node_model_at(world, prefab_node_model, zox_id(ModelBoxNode),
        (byte3) { 0, nsize.y - 1, 0 }, (byte3) { nsize.x, 1, nsize.z }, 2);
    zox_setv(row, NodeDepth, depth);
    new_link_single_node(world, box, row);
    new_link_single_node(world, row, spawn_node_model_end(world));
    return spawn_model_graph(world, 0, "finger", e);
}
