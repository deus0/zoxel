#ifndef zox_module_universe
// clothes found and logged, for body_views and outline_views; the clothes test plays the game (gam/zoxel/characters/tst/parts)
#define zox_tst_clothes_max 8
typedef struct {
    entity slot;
    entity item;
    entity model;
} zox_tst_cloth;

// a worn item's model in its slot's body: the one fitted to its character's build, as the combine takes it
static inline entity zox_tst_clothes_model(ecs* world, entity slot, entity item) {
    entity e = slot;
    while (zox_valid(e) && !zox_has(e, BodyBuild)) {
        e = zox_get_parent(world, e);
    }
    const entity model = get_item_model(world, item);
    return zox_valid(e) ? part_build_model(world, model, zox_getv(e, BodyBuild)) : model;
}

// every worn clothes slot (anchor over, an item in it) under a slot, depth first: empty ones (armour's) aren't clothes
static inline void zox_tst_clothes_find(ecs* world, entity slot, zox_tst_cloth* clothes, int* count) {
    const entity item = zox_get_link(world, slot, DataLink);
    if (zox_getv(slot, SlotAnchor) == body_anchor_over && zox_valid(item) && *count < zox_tst_clothes_max) {
        clothes[(*count)++] = (zox_tst_cloth) { slot, item, zox_tst_clothes_model(world, slot, item) };
    }
    entity slots[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, slot, slots, zox_children_capacity, zox_id(Slot));
    for (uint k = 0; k < length; k++) {
        zox_tst_clothes_find(world, slots[k], clothes, count);
    }
}

// the letter of the body voxel's colour: the first piece of clothes with it, else skin
static inline char zox_tst_clothes_letter(ecs* world, color_rgb c, const zox_tst_cloth* clothes, int count) {
    for (int i = 0; i < count; i++) {
        if (!zox_valid(clothes[i].model) || !zox_has(clothes[i].model, ColorRGBs)) {
            continue;
        }
        const ColorRGBs* colors = zox_get(clothes[i].model, ColorRGBs);
        for (int j = 0; j < colors->length; j++) {
            if (color_rgb_equals(colors->value[j], c)) {
                return zox_has(clothes[i].item, Shirt) ? 'S' : zox_has(clothes[i].item, Shorts) ? 'P' :
                    zox_has(clothes[i].item, Shoes) ? 'B' : '?';
            }
        }
    }
    return 'o';
}

// every part's place and size in the body, to fit clothes to them
static inline void zox_tst_clothes_log_parts(ecs* world, entity slot) {
    const entity part = zox_get_link(world, slot, DataLink);
    if (zox_valid(part) && zox_getv(slot, SlotAnchor) != body_anchor_over) {
        const byte3 position = zox_getv(slot, PartPosition), size = zox_getv(slot, PartSize);
        zox_log("[tst]   part [%s] at [%ix%ix%i] size [%ix%ix%i]", zox_get_name(part),
            position.x, position.y, position.z, size.x, size.y, size.z);
    }
    entity slots[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, slot, slots, zox_children_capacity, zox_id(Slot));
    for (uint k = 0; k < length; k++) {
        zox_tst_clothes_log_parts(world, slots[k]);
    }
}

// the body seen from the front (+z, nearest voxel) and the side (-x), top row first
void zox_tst_clothes_log_body(ecs* world, entity character, const zox_tst_cloth* clothes, int count) {
    const entity body = zox_get_link(world, character, VoxLink);
    const byte3 size = zox_getv(character, BodySize);
    const byte depth = zox_getv(body, NodeDepth);
    const VoxelNode* voxels = zox_get(body, VoxelNode);
    const ColorRGBs* colors = zox_get(body, ColorRGBs);
    zox_log("[tst] body [%ix%ix%i], front | side", size.x, size.y, size.z);
    char line[600];
    for (int y = size.y - 1; y >= 0; y--) {
        int n = 0;
        for (int x = 0; x < size.x; x++) {
            char letter = ' ';
            for (int z = size.z - 1; z >= 0; z--) {
                const byte v = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
                if (v) {
                    letter = zox_tst_clothes_letter(world, colors->value[v - 1], clothes, count);
                    break;
                }
            }
            line[n++] = letter;
        }
        line[n++] = ' ';
        line[n++] = '|';
        line[n++] = ' ';
        for (int z = 0; z < size.z; z++) {
            char letter = ' ';
            for (int x = 0; x < size.x; x++) {
                const byte v = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
                if (v) {
                    letter = zox_tst_clothes_letter(world, colors->value[v - 1], clothes, count);
                    break;
                }
            }
            line[n++] = letter;
        }
        line[n] = 0;
        zox_log("[tst] %3i %s", y, line);
    }
}

#endif
