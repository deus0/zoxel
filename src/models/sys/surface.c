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
            const float u = 16.0f / block_box_bounds(world, box, depth, &lower, &upper);
            surface_box(voxels, depth, colour, surface, shades, motif_hash(salt, i, 0, 0),
                (int[3]) { lower.x, lower.y, lower.z }, (int[3]) { upper.x, upper.y, upper.z }, u);
        }
    }
    zox_octree_lock_end(write_lock);
}
