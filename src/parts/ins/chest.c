// a chest, shaped like a person's (a v from the shoulders): four ellipsoid blobs in its blueprint bounds (nsize)
//  - belly: narrow, at the bottom, up into the ribs
//  - ribs: wider, the upper chest
//  - yoke: the full width, a band where the shoulders join
//  - waist: between the belly and the ribs, so they're one body, not two blobs pinched together
//  - flatter front to back than across, its depth is the realm's scale (gam/zoxel/characters/sys/body_parts.c)
//  - its build (fun/build.c): muscle broadens the yoke (its shoulders) and ribs, fat rounds and widens the belly (out
//    front) and waist; across and front to back only, their heights kept
//  - clothes are fitted round the same blobs at every build (chest_fit_boxes, spawn_blueprint_shirt), stretched
//    across with the body's (parts' sys/combine.c)
#define chest_blobs_count 4
typedef struct {
    byte3 center;
    byte3 radius;   // a fill covers center ± radius (voctree_fill_ellipsoid), its size node is twice this
} chest_blob;

// a blob's radius: its height's, across and front to back parts of the bounds (inside its widest build's)
static inline byte3 chest_radius(byte3 nsize, float x, byte y, float z) {
    const byte3 most = part_build_bounds(nsize);
    return (byte3) { (byte) float_min(nsize.x * x, most.x / 2), y, (byte) float_min(nsize.z * z, most.z / 2) };
}

// its blobs at a build: from 0 across (centred on the widest), their backs on one line (the ribs'), the belly's out
//  front of it
static inline void get_chest_blobs(byte3 nsize, float2 build, chest_blob* blobs) {
    const byte top = 2 * (nsize.y / 2) - 1;     // the highest voxel, under the bounds' top
    const float m = build.x, f = build.y;
    // the belly reaches up into the ribs, so they overlap where both are wide (top / 4 met only their tips: a pinch,
    //  tst realm_models)
    const byte3 belly = chest_radius(nsize, 0.22f + 0.04f * m + 0.2f * f, (5 * top) / 16,
        0.3f + 0.04f * m + 0.38f * f);
    const byte3 ribs = chest_radius(nsize, 0.3f + 0.12f * m + 0.06f * f, (5 * top) / 16, 0.42f + 0.12f * m + 0.04f * f);
    const byte3 yoke = chest_radius(nsize, 0.36f + 0.28f * m, top / 8, 0.34f + 0.1f * m);
    const byte belly_middle = belly.y, ribs_middle = top - ribs.y;
    const byte3 waist = chest_radius(nsize, 0.27f + 0.06f * m + 0.08f * f, (ribs_middle - belly_middle) / 2 + 1,
        0.38f + 0.06f * m + 0.1f * f);
    const byte cx = byte_max(byte_max(belly.x, ribs.x), byte_max(yoke.x, waist.x));
    const byte spine = byte_max(ribs.z, byte_max(yoke.z, waist.z));
    blobs[0] = (chest_blob) { { cx, belly.y, spine - ribs.z + belly.z }, belly };
    blobs[1] = (chest_blob) { { cx, top - ribs.y, spine }, ribs };
    blobs[2] = (chest_blob) { { cx, top - yoke.y - 1, spine }, yoke };
    // the waist joins them, between the belly's widest and the ribs' (last, the shirt reads 0 to 2 by place)
    blobs[3] = (chest_blob) { { cx, (belly_middle + ribs_middle) / 2, spine }, waist };
}

// how far the shoulders sit above centred on the chest, in body voxels (character_body_spawn_system): level with the yoke
static inline int body_shoulder_offset_y() {
    const short chest_width = octree_size(body_limb_depth());
    return (5 * int_floorf(0.56f * chest_width)) / 8;
}

// how far the shoulders dig into the chest's sides, in body voxels: 2 at Block Res 4, scaled with it so a finer body
//  keeps its shape (the shoulders' tips under the shirt's sleeves)
static inline byte body_shoulder_dig() {
    return body_limb_depth() > 4 ? 2 << (body_limb_depth() - 4) : 2;
}

// the box a blob fills: its corner and size, in voxels
static inline void chest_blob_box(chest_blob blob, byte3* corner, byte3* size) {
    *corner = (byte3) { blob.center.x - blob.radius.x, blob.center.y - blob.radius.y, blob.center.z - blob.radius.z };
    *size = (byte3) { 2 * blob.radius.x + 1, 2 * blob.radius.y + 1, 2 * blob.radius.z + 1 };
}

// the boxes clothes fit round the chest's blobs (chest_blob_box) at every build (the game's, builds[0] the one they're
//  fitted to: part_builds_spawn's first), each build's sized as the first's (a body's clothes stretched across with its
//  chest, parts' sys/combine.c, back to its own): the first's or more, a fat belly out front, a muscular yoke broad
static inline void chest_fit_boxes(byte3 nsize, const float2* builds, byte builds_count, byte3* corners, byte3* sizes) {
    const float2 middle = body_build_middle;    // none given: an average build's alone
    if (!builds || !builds_count) {
        builds = &middle;
        builds_count = 1;
    }
    float2 average = float2_one;
    float3 low[chest_blobs_count], high[chest_blobs_count];
    for (byte b = 0; b < builds_count; b++) {
        chest_blob blobs[chest_blobs_count];
        get_chest_blobs(nsize, builds[b], blobs);
        // its bounds (its blobs start at 0 across)
        float2 bounds = float2_zero;
        for (byte i = 0; i < chest_blobs_count; i++) {
            bounds.x = float_max(bounds.x, blobs[i].center.x + blobs[i].radius.x + 1);
            bounds.y = float_max(bounds.y, blobs[i].center.z + blobs[i].radius.z + 1);
        }
        if (!b) {
            average = bounds;
        }
        const float x = average.x / bounds.x, z = average.y / bounds.y;
        for (byte i = 0; i < chest_blobs_count; i++) {
            byte3 corner, size;
            chest_blob_box(blobs[i], &corner, &size);
            const float3 a = { corner.x * x, corner.y, corner.z * z };
            const float3 c = { (corner.x + size.x) * x, corner.y + size.y, (corner.z + size.z) * z };
            low[i] = b ? float3_min(low[i], a) : a;
            high[i] = b ? float3_max(high[i], c) : c;
        }
    }
    for (byte i = 0; i < chest_blobs_count; i++) {
        corners[i] = (byte3) { (byte) floorf(low[i].x), (byte) low[i].y, (byte) floorf(low[i].z) };
        sizes[i] = (byte3) { (byte) ceilf(high[i].x) - corners[i].x, (byte) high[i].y - corners[i].y,
            (byte) ceilf(high[i].z) - corners[i].z };
    }
}

// the chest's blobs at a build, as lobes (their sizes twice their radii)
byte chest_lobes(part_shape shape, float2 build, byte3* centres, byte3* sizes, byte capacity) {
    if (!part_lobes_fit("chest", chest_blobs_count, capacity)) {
        return 0;
    }
    chest_blob blobs[chest_blobs_count];
    get_chest_blobs(shape.nsize, build, blobs);
    for (byte i = 0; i < chest_blobs_count; i++) {
        centres[i] = blobs[i].center;
        sizes[i] = byte3_scale(blobs[i].radius, 2);
    }
    return chest_blobs_count;
}

// its blobs at a build (chest_lobes, its other builds' models part_builds_spawn)
entity spawn_blueprint_chest(ecs* world, entity realm, part_shape shape, byte depth, color chest_color, float2 build) {
    byte3 centres[chest_blobs_count], sizes[chest_blobs_count];
    entity shapes[chest_blobs_count];
    const char* names[] = { "belly", "ribs", "yoke", "waist" };
    chest_lobes(shape, build, centres, sizes, chest_blobs_count);
    for (byte i = 0; i < chest_blobs_count; i++) {
        shapes[i] = child_named(world, realm, zox_id(Shape3), names[i]);
    }
    return spawn_blueprint_build_lobes(world, "chest", chest_color, shapes, depth, centres, sizes, chest_blobs_count);
}
