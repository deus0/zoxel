// a model's picture: one side of its voxels on pixels, for its icon (model_bake_step, a texture graph's node) and its
//  block's faces (sys/vox_texture.c)
typedef struct {
    const VoxelNode* voxels;
    const color_rgb* colors;    // a voxel's: its value - 1
    const byte* materials;      // NULL: all solid
    float alpha;                // a see through voxel's, over the solid one behind it (a potion's liquid behind glass)
    byte depth;                 // its voxels read at
    byte side;
    int2 size;                  // how much of the side, from its corner, in those voxels
} VoxSide;

// a pixel of a side's voxel, k in from it
static inline byte vox_side_voxel(const VoxSide* v, int x, int y, int k) {
    const int length = octree_size(v->depth);
    const byte high = v->side == direction_right || v->side == direction_up || v->side == direction_front;
    const byte in = high ? length - 1 - k : k;
    const byte3 position = v->side == direction_left || v->side == direction_right ? (byte3) { in, y, x } :
        v->side == direction_down || v->side == direction_up ? (byte3) { x, in, y } : (byte3) { x, y, in };
    return getv_VoxelNode(v->voxels, v->depth, position);
}

// v's side drawn flat on data, its corner at offset: each pixel its first voxel in; a pixel with none left as it was.
//  Depths (NULL: not kept) each pixel's, 1 its first voxels, only written where it's drawn
void draw_vox_side(color* data, byte* depths, int2 size, int2 offset, const VoxSide* v) {
    const int length = octree_size(v->depth);
    for (int y = 0; y < v->size.y; y++) {
        for (int x = 0; x < v->size.x; x++) {
            int k = 0;
            byte voxel = 0;
            while (k < length && !(voxel = vox_side_voxel(v, x, y, k))) {
                k++;
            }
            if (!voxel) {
                continue;
            }
            const int index = int2_array_index(int2_add((int2) { x, y }, offset), size);
            data[index] = color_rgb_to_color(v->colors[voxel - 1]);
            if (depths) {
                depths[index] = int_min(k + 1, 255);
            }
            if (!v->materials || v->materials[voxel] == zox_block_material_solid) {
                continue;
            }
            for (k++; k < length; k++) {
                const byte behind = vox_side_voxel(v, x, y, k);
                if (behind && v->materials[behind] == zox_block_material_solid) {
                    data[index] = color_mix(data[index], color_rgb_to_color(v->colors[behind - 1]), v->alpha);
                    break;
                }
            }
        }
    }
}

// a model's see through alpha (its see through mesh's material's: set_vox_lods_materials)
static inline float vox_see_through_alpha(ecs* world, entity vox) {
    const entity mesh = zox_get_child_by_id(world, vox, zox_id(TransparentMesh));
    return zox_valid(mesh) ? instance_see_through_alpha(world, mesh) : zox_see_through_alpha;
}

// a side of a model size big: how wide and tall it is
static inline int2 vox_side_size(int3 size, byte side) {
    return side == direction_left || side == direction_right ? (int2) { size.z, size.y } :
        side == direction_down || side == direction_up ? (int2) { size.x, size.z } : (int2) { size.x, size.y };
}

// a drawn side (from, its depths) put on data by its pixels' middle, not its box's (a potion stands off its box's), over
//  what's there; depths (NULL: not kept) too
static void model_bake_place(color* data, byte* depths, int2 size, const color* from, const byte* from_depths, int2 from_size) {
    int2 low = from_size, high = { -1, -1 };
    for (int i = 0; i < from_size.x * from_size.y; i++) {
        if (from_depths[i]) {
            const int2 p = { i % from_size.x, i / from_size.x };
            low = (int2) { int_min(low.x, p.x), int_min(low.y, p.y) };
            high = (int2) { int_max(high.x, p.x), int_max(high.y, p.y) };
        }
    }
    const int2 offset = { (size.x - (high.x - low.x + 1)) / 2 - low.x, (size.y - (high.y - low.y + 1)) / 2 - low.y };
    for (int y = low.y; y <= high.y; y++) {
        for (int x = low.x; x <= high.x; x++) {
            const int i = y * from_size.x + x;
            const int index = (y + offset.y) * size.x + x + offset.x;
            if (from_depths[i]) {
                data[index] = from[i];
                if (depths) {
                    depths[index] = from_depths[i];
                }
            }
        }
    }
}

// a model bake node's step: its "model" (PinA) drawn from its "side" (PinB) in the middle of e's pixels, over what's
//  there, its depths e's (TextureDepth); at a coarser depth if it's too big for them
void model_bake_step(const StackRun* run, entity e, TextureData* data, int2 size) {
    ecs* world = run->world;
    TextureDepth* depths = zox_has(e, TextureDepth) ? zox_getm(e, TextureDepth) : NULL;
    if (depths) {
        resize_TextureDepth(depths, size.x * size.y);
        memset(depths->value, 0, size.x * size.y);
    }
    const entity model = stack_input_link(run, zox_id(PinA));
    if (!zox_valid(model)) {
        return;     // a graph's preview, or a model gone before its icon was drawn
    }
    if (!zox_has(model, VoxelNode) || !zox_has(model, ColorRGBs) || !zox_has(model, ChunkSize) || !zox_has(model, NodeDepth)) {
        zox_loge("[model_bake] [%s] isn't a model, for texture [%s]", zox_getn(model), zox_getn(e));
        return;
    }
    const byte model_depth = zox_getv(model, NodeDepth);
    const byte* side = stack_input(run, zox_id(PinB), zox_id(ByteValue));
    byte materials[256];
    const byte see_through = vox_material_table(zox_has(model, MaterialIDs) ? zox_get(model, MaterialIDs) : NULL, materials);
    VoxSide v = {
        .voxels = zox_get(model, VoxelNode),
        .colors = zox_get(model, ColorRGBs)->value,
        .materials = see_through ? materials : NULL,
        .alpha = see_through ? vox_see_through_alpha(world, model) : 0,
        .depth = model_depth,
        .side = side ? *side : direction_front };
    v.size = vox_side_size(zox_getv(model, ChunkSize), v.side);
    const byte texture_depth = next_power_of_two_root(int_max(size.x, size.y));
    while (v.depth && (v.depth > texture_depth || v.size.x > size.x || v.size.y > size.y)) {
        v.depth--;
        v.size = (int2) { (v.size.x + 1) / 2, (v.size.y + 1) / 2 };
    }
    color* side_data = malloc(sizeof(color) * v.size.x * v.size.y);
    byte* side_depths = calloc(v.size.x * v.size.y, 1);
    // the model's octree locked while read, writers can run alongside (thread_safety.md)
    spinlock* lock = zox_octree_lock(world, model);
    zox_octree_read_begin(lock);
    draw_vox_side(side_data, side_depths, v.size, int2_zero, &v);
    zox_octree_read_end(lock);
    model_bake_place(data->value, depths ? depths->value : NULL, size, side_data, side_depths, v.size);
    free(side_data);
    free(side_depths);
}
