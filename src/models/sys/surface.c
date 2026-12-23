// a surface node (ModelSurfaceNode): the voxels seen of its NodeVoxel, a palette colour, drawn as its NodeSurface
//  (gen/surfaces.c) in shades of that colour, added to the palette
//  - a voxel is of the last box drawn over it (the block box nodes before it), so each box is a piece of its own
//  - the voxel under a seen one takes its shade: half detail, the commonest of 2 x 2 x 2, keeps the grain. The rest
//    inside keep the colour, so a model stays about as light

// an axis out of a box's voxel p into air (y first: a top edge is the top's) and the way along it, 3 if none
static byte surface_open_axis(const VoxelNode* voxels, byte depth, const int* p, const int* lower, const int* upper, int* way) {
    const int length = octree_size(depth);
    const byte axes[3] = { 1, 2, 0 };
    for (byte i = 0; i < 3; i++) {
        const byte a = axes[i];
        for (*way = 1; *way >= -1; *way -= 2) {
            if (p[a] != (*way > 0 ? upper[a] - 1 : lower[a])) {
                continue;
            }
            int out[3] = { p[0], p[1], p[2] };
            out[a] += *way;
            if (out[a] < 0 || out[a] >= length || !getv_VoxelNode(voxels, depth, (byte3) { out[0], out[1], out[2] })) {
                return a;
            }
        }
    }
    return 3;
}

// p on a side of the box, not inside it
static inline byte surface_on_side(const int* p, const int* lower, const int* upper) {
    return p[0] == lower[0] || p[1] == lower[1] || p[2] == lower[2] ||
        p[0] == upper[0] - 1 || p[1] == upper[1] - 1 || p[2] == upper[2] - 1;
}

// a box's voxels of colour, seen, in its surface's shades
static void surface_box(VoxelNode* voxels, byte depth, byte colour, surface_type surface, const byte* shades, uint salt,
    const int* lower, const int* upper, float u)
{
    const float3 size = { (upper[0] - lower[0]) * u, (upper[1] - lower[1]) * u, (upper[2] - lower[2]) * u };
    int p[3], way;
    for (p[0] = lower[0]; p[0] < upper[0]; p[0]++) for (p[1] = lower[1]; p[1] < upper[1]; p[1]++) for (p[2] = lower[2]; p[2] < upper[2]; p[2]++) {
        const byte3 place = { p[0], p[1], p[2] };
        if (!surface_on_side(p, lower, upper) || getv_VoxelNode(voxels, depth, place) != colour) {
            continue;
        }
        const byte axis = surface_open_axis(voxels, depth, p, lower, upper, &way);
        if (axis > 2) {
            continue;
        }
        const float3 at = { (p[0] - lower[0] + 0.5f) * u, (p[1] - lower[1] + 0.5f) * u, (p[2] - lower[2] + 0.5f) * u };
        const SurfaceSpot spot = surface_spot(surface, at, size, axis, u);
        const byte shade = shades[surface_shade(surface, &spot, motif_hash(salt, axis, 0, 0))];
        if (shade == colour) {
            continue;
        }
        set_VoxelNode(voxels, depth, place, shade);
        int under[3] = { p[0], p[1], p[2] };
        under[axis] -= way;
        const byte3 below = { under[0], under[1], under[2] };
        const byte thick = under[axis] >= lower[axis] && under[axis] < upper[axis];
        if (thick && surface_open_axis(voxels, depth, under, lower, upper, &way) > 2 && getv_VoxelNode(voxels, depth, below) == colour) {
            set_VoxelNode(voxels, depth, below, shade);
        }
    }
}

// a round box's (NodeBulge) voxels of colour, seen from outside it, in its surface's shades: its side's pattern runs round
//  it, measured at a block's width, so the staves of rounds over each other line up; staves run on up the whole block
static void surface_round(VoxelNode* voxels, byte depth, byte colour, surface_type surface, const byte* shades, uint salt,
    int3 lower, int3 upper, float bulge, float u)
{
    const float round = (float) M_PI * 16;
    const byte staves = surface == surface_staves;
    const float3 middle = { (lower.x + upper.x) * 0.5f, 0, (lower.z + upper.z) * 0.5f };
    for (int x = lower.x; x < upper.x; x++) for (int y = lower.y; y < upper.y; y++) for (int z = lower.z; z < upper.z; z++) {
        const byte3 place = { x, y, z };
        if (!block_round_has(bulge, lower, upper, (int3) { x, y, z }) || getv_VoxelNode(voxels, depth, place) != colour) {
            continue;
        }
        // out of it: its top or bottom, else away from its middle, the longer way first
        const float dx = x + 0.5f - middle.x, dz = z + 0.5f - middle.z;
        const byte along_x = fabsf(dx) >= fabsf(dz);
        const int3 out_x = { dx > 0 ? 1 : -1, 0, 0 }, out_z = { 0, 0, dz > 0 ? 1 : -1 };
        const int3 ways[4] = { { 0, 1, 0 }, { 0, -1, 0 }, along_x ? out_x : out_z, along_x ? out_z : out_x };
        const int length = octree_size(depth);
        byte way = 0;
        for (; way < 4; way++) {
            const int3 out = int3_add((int3) { x, y, z }, ways[way]);
            const byte outside = out.x < 0 || out.y < 0 || out.z < 0 || out.x >= length || out.y >= length || out.z >= length;
            if ((way > 1 || out.y < lower.y || out.y >= upper.y) &&
                (outside || !getv_VoxelNode(voxels, depth, int3_to_byte3(out)))) {
                break;
            }
        }
        if (way == 4) {
            continue;
        }
        const byte wall = way > 1;
        const float from = staves && wall ? 0 : lower.y;
        const float3 at = wall ? (float3) { (atan2f(dz, dx) / (2 * (float) M_PI) + 0.5f) * round, (y + 0.5f - from) * u, 0 } :
            (float3) { (x - lower.x + 0.5f) * u, 0, (z - lower.z + 0.5f) * u };
        const float3 size = wall ? (float3) { round, staves ? 16 : (upper.y - lower.y) * u, 0 } :
            (float3) { (upper.x - lower.x) * u, 0, (upper.z - lower.z) * u };
        const SurfaceSpot spot = surface_spot(surface, at, size, wall ? 2 : 1, u);
        const byte shade = shades[surface_shade(surface, &spot, motif_hash(salt, wall, 0, 0))];
        if (shade == colour) {
            continue;
        }
        set_VoxelNode(voxels, depth, place, shade);
        // the one under it the same, for half detail
        const int3 under = int3_sub((int3) { x, y, z }, ways[way]);
        if (block_round_has(bulge, lower, upper, under) && under.y >= lower.y && under.y < upper.y &&
            getv_VoxelNode(voxels, depth, int3_to_byte3(under)) == colour) {
            set_VoxelNode(voxels, depth, int3_to_byte3(under), shade);
        }
    }
}

// colour's shades added to the palette (voxels: their places in it, colour itself the plain one)
static void surface_colors(ColorRGBs* colors, byte colour, surface_type surface, byte* voxels) {
    const color_rgb fill = colors->value[colour - 1];
    for (byte i = 0; i < surface_shades; i++) {
        voxels[i] = colour;
        if (i != surface_plain) {
            add_to_ColorRGBs(colors, block_shade(fill, surface_shade_factors[surface][i]));
            voxels[i] = colors->length;
        }
    }
}

static void model_surface_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    const byte colour = zox_getv(node, NodeVoxel), surface = zox_getv(node, NodeSurface);
    if (!zox_has(vox, VoxelNode) || !zox_has(vox, ColorRGBs)) {
        zox_loge("[surface] model [%s] has no vox", zox_getn(vox));
        return;
    }
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    if (!colour || colour > colors->length || surface >= surface_end) {
        zox_loge("[surface] [%s] has no colour [%i] or surface [%i]", zox_getn(vox), colour, surface);
        return;
    }
    byte shades[surface_shades];
    surface_colors(colors, colour, surface, shades);
    uint random = block_node_random(world, run, vox);
    const uint salt = noise_rand(&random);
    run->seed = random;
    VoxelNode* voxels = zox_getm(vox, VoxelNode);
    const byte depth = zox_getv(vox, NodeDepth);
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    for (int i = run->step - 2; i >= 0; i--) {     // the boxes before it, the last first (run->step: the next)
        const entity box = s->stack->steps[i].node;
        if (zox_has(box, ModelBlockBoxNode) && zox_getv(box, NodeVoxel) == colour) {
            int3 lower, upper;
            const int block = block_box_bounds(world, box, depth, &lower, &upper);
            const float u = 16.0f / block, bulge = block_box_bulge(world, box, block);
            if (bulge >= 0) {
                surface_round(voxels, depth, colour, surface, shades, salt, lower, upper, bulge, u);
                continue;
            }
            surface_box(voxels, depth, colour, surface, shades, motif_hash(salt, i, 0, 0),
                (int[3]) { lower.x, lower.y, lower.z }, (int[3]) { upper.x, upper.y, upper.z }, u);
        }
    }
    zox_octree_lock_end(write_lock);
}
