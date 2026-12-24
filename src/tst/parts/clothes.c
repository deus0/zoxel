// tst: clothes, the player wears the realm's cubey gear: a shirt over the chest, shorts over the hips, a shoe over each foot
//  - each slot (ShirtSlot, ShortsSlot, ShoeSlot) is worn over its part (body_anchor_over) and holds the right item
//  - each piece covers its part: as wide on x and z or wider, its voxels from 0 (else it sits off it), its model has voxels, its colours are merged into the body
//  - its skin (clothes_skin.c), built with its arms and again with an XR wearer's long arms: each piece's vertices weighted
//      to only the parts under it, and posed (arms up, out, a stride, sitting...) they stay on them, no edge stretched
//  - none have a bone of their own; their MaskOctree includes the hollow inside and guides fitting without weighting air
//  - the shirt never follows a forearm or hand; its torso and sleeves use the body volumes they enclose
//  - the shirt and shorts placed as the combine places them: their own models' voxels mapped to their slots, none of their
//      colours where they have none; the shirt covers the chest's front where its own model has a front cell
//  - logs the body from the front and the side, and a slice through each piece from above: S shirt, P shorts, B shoes, o skin
//  - at every Block Res from 4 (bodies a voxel thick, the least clothes fit) to the max, a run each (zox_tst_set_sweep)
//  - run: bash bsh/tst.sh clothes

// slots holding a part, under (and with) a slot, over anchored ones (clothes) apart
static inline int zox_tst_clothes_part_slots(ecs* world, entity slot, int* over) {
    int count = 0;
    if (zox_valid(zox_get_link(world, slot, DataLink))) {
        if (zox_getv(slot, SlotAnchor) == body_anchor_over) {
            (*over)++;
        } else {
            count++;
        }
    }
    entity slots[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, slot, slots, zox_children_capacity, zox_id(Slot));
    for (uint k = 0; k < length; k++) {
        count += zox_tst_clothes_part_slots(world, slots[k], over);
    }
    return count;
}

byte zox_tst_clothes_long_arms = 0;

byte zox_tst_clothes_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "the player's body combined with its clothes";
    const entity character = zox_tst_player_character(world);
    const entity chest_slot = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(Body)) : 0;
    if (!zox_valid(chest_slot) || !zox_has(character, BodyDirty) || zox_getv(character, BodyDirty) != zox_generate_body_end) {
        return 0;
    }
    const entity body = zox_get_link(world, character, VoxLink);
    if (!zox_valid(body) || zox_has(body, CombineVox)) {
        return 0;
    }
    // its skeleton mesh weighted (its clothes' vertices checked), none newer building
    const entity skeleton = get_skeleton(world, character);
    const entity mesh = zox_valid(skeleton) ? zox_get_link(world, skeleton, ActiveMesh) : 0;
    //  - and meshed from its new voxels: the old mesh (its vertices the last build's) stays active until then
    if (!zox_valid(mesh) || !zox_has(mesh, BoneIndexes) || zox_valid(zox_get_link(world, skeleton, PreparingMesh)) ||
        zox_has(mesh, SkeletonMeshStale) || !is_skeleton_mesh_ready(world, mesh) || zox_has(body, VoxelNodeDirty) ||
        zox_has(body, VoxelNodePostDirty) || zox_has(body, ChunkUpdate)) {
        return 0;
    }
    zox_tst_cloth clothes[zox_tst_clothes_max];
    int count = 0;
    zox_tst_clothes_find(world, chest_slot, clothes, &count);
    for (int i = 0; i < count; i++) {
        if (!zox_valid(clothes[i].item) || !zox_getv(clothes[i].slot, PartSize).x) {
            return 0;
        }
    }
    // built again with an XR wearer's long arms (ArmLength): its hands hang past the shorts' sides
    if (count && !zox_tst_clothes_long_arms) {
        zox_tst_clothes_skin(world, character, clothes, count, "arms");
        zox_tst_clothes_long_arms = 1;
        zox_setv(character, ArmLength, 0.8f);
        zox_setv(character, BodyDirty, zox_generate_body_start);
        return 0;
    }
    return count > 0;
}

// a slice of the body at a height, seen from above (front, +z, at the bottom)
void zox_tst_clothes_log_slice(ecs* world, entity character, int y, const zox_tst_cloth* clothes, int count) {
    const entity body = zox_get_link(world, character, VoxLink);
    const byte3 size = zox_getv(character, BodySize);
    const byte depth = zox_getv(body, NodeDepth);
    const VoxelNode* voxels = zox_get(body, VoxelNode);
    const ColorRGBs* colors = zox_get(body, ColorRGBs);
    zox_log("[tst] slice at y [%i], from above", y);
    char line[300];
    for (int z = 0; z < size.z; z++) {
        int n = 0;
        for (int x = 0; x < size.x; x++) {
            const byte v = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
            line[n++] = v ? zox_tst_clothes_letter(world, colors->value[v - 1], clothes, count) : ' ';
        }
        line[n] = 0;
        zox_log("[tst] %3i %s", z, line);
    }
}

// whether a model has a voxel on its x = 0 (axis 0) or z = 0 (axis 2) side: a body copies a part's voxels from 0,
//  centred by its size, so a gap there shifts it off its part (build_body_parts, combine_vox_system)
static inline byte zox_tst_clothes_starts_at_0(ecs* world, entity model, byte axis) {
    const byte depth = zox_getv(model, NodeDepth);
    const int3 size = zox_getv(model, ChunkSize);
    const VoxelNode* voxels = zox_get(model, VoxelNode);
    const int across = axis == 0 ? size.z : size.x;
    for (int a = 0; a < across; a++) {
        for (int y = 0; y < size.y; y++) {
            const byte3 position = axis == 0 ? (byte3) { 0, y, a } : (byte3) { a, y, 0 };
            if (getv_VoxelNode(voxels, depth, position)) {
                return 1;
            }
        }
    }
    return 0;
}

static inline void zox_tst_clothes_part_types(ecs* world, entity slot, byte* types) {
    const entity part = zox_get_link(world, slot, DataLink);
    const byte index = zox_getv(slot, PartIndex);
    if (zox_valid(part) && index) {
        types[index] = zox_getv(part, SlotType);
    }
    entity slots[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, slot, slots, zox_children_capacity, zox_id(Slot));
    for (uint k = 0; k < length; k++) {
        zox_tst_clothes_part_types(world, slots[k], types);
    }
}

// a piece's voxels placed into the body as the combine places them (chunks3's combine_vox_system): from its slot's
//  position, its size placed (PartSize: x and z stretched by combine_across, its rows repeated or skipped to its height),
//  each placed cell its own voxel's colour. Counts each cell: landed (its colour there), left out (air: beside a part it
//  isn't joined to), under another piece, other (any other colour: skin over it), and extra (its colour where it has none)
typedef struct {
    int expected, landed, left_out, under, other, extra;
} zox_tst_clothes_placing;

static inline byte zox_tst_clothes_is_color(const ColorRGBs* colors, color_rgb c) {
    for (int j = 0; j < colors->length; j++) {
        if (color_rgb_equals(colors->value[j], c)) {
            return 1;
        }
    }
    return 0;
}

static inline zox_tst_clothes_placing zox_tst_clothes_placed(ecs* world, entity body, zox_tst_cloth cloth,
    const zox_tst_cloth* clothes, int count)
{
    zox_tst_clothes_placing counts = { 0 };
    const byte depth = zox_getv(body, NodeDepth), own_depth = zox_getv(cloth.model, NodeDepth);
    const VoxelNode* voxels = zox_get(body, VoxelNode);
    const ColorRGBs* body_colors = zox_get(body, ColorRGBs);
    const VoxelNode* own_voxels = zox_get(cloth.model, VoxelNode);
    const ColorRGBs* colors = zox_get(cloth.model, ColorRGBs);
    const int3 own = zox_getv(cloth.model, ChunkSize);
    const int3 origin = byte3_to_int3(zox_getv(cloth.slot, PartPosition));
    const int3 placed = byte3_to_int3(zox_getv(cloth.slot, PartSize));
    int3 p;
    for (p.x = 0; p.x < placed.x; p.x++)
    for (p.y = 0; p.y < placed.y; p.y++)
    for (p.z = 0; p.z < placed.z; p.z++) {
        const byte3 o = { combine_across(p.x, own.x, placed.x), p.y * own.y / placed.y, combine_across(p.z, own.z, placed.z) };
        const byte v = getv_VoxelNode(own_voxels, own_depth, o);
        const byte b = getv_VoxelNode(voxels, depth, int3_to_byte3(int3_add(origin, p)));
        const color_rgb c = b ? body_colors->value[b - 1] : (color_rgb) { 0 };
        if (!v) {
            // its colours where it has none, unless another piece has them too
            byte others = 0;
            for (int i = 0; i < count && b; i++) {
                others |= clothes[i].item != cloth.item && zox_valid(clothes[i].model) &&
                    zox_tst_clothes_is_color(zox_get(clothes[i].model, ColorRGBs), c);
            }
            counts.extra += b && zox_tst_clothes_is_color(colors, c) && !others;
            continue;
        }
        counts.expected++;
        if (!b) {
            counts.left_out++;
        } else if (color_rgb_equals(c, colors->value[v - 1])) {
            counts.landed++;
        } else if (zox_tst_clothes_letter(world, c, clothes, count) != 'o') {
            counts.under++;
        } else {
            counts.other++;
        }
    }
    zox_log("[tst] [%s] own [%ix%ix%i] placed [%ix%ix%i]: [%i] voxels, landed [%i] left out [%i] under another [%i] other [%i] extra [%i]",
        zox_get_name(cloth.item), own.x, own.y, own.z, placed.x, placed.y, placed.z, counts.expected, counts.landed,
        counts.left_out, counts.under, counts.other, counts.extra);
    return counts;
}

// a body cell beside another part's voxel (its bone not part's): where the combine leaves clothes out, a gap
//  between parts that move apart (chunks3's combine_part_touches)
static inline byte zox_tst_clothes_beside_other(const BoneNode* parts, byte depth, byte3 size, int3 p, byte part) {
    for (byte d = 0; d < 6; d++) {
        const int3 q = int3_add(p, get_direction_int3(d));
        if (q.x < 0 || q.y < 0 || q.z < 0 || q.x >= size.x || q.y >= size.y || q.z >= size.z) {
            continue;
        }
        const byte other = getv_BoneNode(parts, depth, int3_to_byte3(q));
        if (other && other != part) {
            return 1;
        }
    }
    return 0;
}

// a piece's front (+z) at a placed x and y, its own model placed there as above: its nearest placed cell, -1 a gap
//  in its design (a neck cut, a hole in a pattern)
static inline int zox_tst_clothes_front(ecs* world, zox_tst_cloth cloth, int x, int y) {
    const VoxelNode* own_voxels = zox_get(cloth.model, VoxelNode);
    const byte own_depth = zox_getv(cloth.model, NodeDepth);
    const int3 own = zox_getv(cloth.model, ChunkSize);
    const int3 placed = byte3_to_int3(zox_getv(cloth.slot, PartSize));
    if (x < 0 || y < 0 || x >= placed.x || y >= placed.y) {
        return -1;
    }
    for (int z = placed.z - 1; z >= 0; z--) {
        const byte3 o = { combine_across(x, own.x, placed.x), y * own.y / placed.y, combine_across(z, own.z, placed.z) };
        if (getv_VoxelNode(own_voxels, own_depth, o)) {
            return z;
        }
    }
    return -1;
}

int zox_tst_count_voxels(const VoxelNode* node);

void zox_tst_clothes_check(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity chest_slot = zox_get_child_by_id(world, character, zox_id(Body));
    zox_tst_cloth clothes[zox_tst_clothes_max];
    int count = 0;
    zox_tst_clothes_find(world, chest_slot, clothes, &count);
    int shirts = 0, shorts = 0, shoes = 0;
    const entity body = zox_get_link(world, character, VoxLink);
    const ColorRGBs* body_colors = zox_get(body, ColorRGBs);
    for (int i = 0; i < count; i++) {
        const zox_tst_cloth cloth = clothes[i];
        const entity parent_slot = zox_get_parent(world, cloth.slot);
        const entity parent_part = zox_get_link(world, parent_slot, DataLink);
        const byte is_shirt = zox_has(cloth.slot, ShirtSlot) && zox_has(cloth.item, Shirt);
        const byte is_shorts = zox_has(cloth.slot, ShortsSlot) && zox_has(cloth.item, Shorts) && zox_has(parent_part, Hips);
        const byte is_shoe = zox_has(cloth.slot, ShoeSlot) && zox_has(cloth.item, Shoes) &&
            (zox_getv(parent_part, SlotType) == zox_slot_lfoot || zox_getv(parent_part, SlotType) == zox_slot_rfoot);
        zox_tst_check(is_shirt || is_shorts || is_shoe, "[%s] in clothes slot [%i] isn't over its part", zox_get_name(cloth.item), i);
        shirts += is_shirt;
        shorts += is_shorts;
        shoes += is_shoe;
        zox_tst_check(zox_has(cloth.item, EquipItem), "[%s] isn't gear", zox_get_name(cloth.item));
        zox_tst_check(zox_valid(cloth.model) && zox_tst_count_voxels(zox_get(cloth.model, VoxelNode)), "[%s] has no voxels", zox_get_name(cloth.item));
        if (!zox_valid(cloth.model)) {
            continue;
        }
        const byte cloth_depth = zox_getv(cloth.model, NodeDepth);
        const int3 cloth_size = zox_getv(cloth.model, ChunkSize);
        const VoxelNode* cloth_voxels = zox_get(cloth.model, VoxelNode);
        const MaskOctree* volume = zox_has(cloth.model, MaskOctree) ? zox_get(cloth.model, MaskOctree) : NULL;
        int volume_cells = 0, hollow_cells = 0;
        if (volume) {
            for (int x = 0; x < cloth_size.x; x++)
            for (int y = 0; y < cloth_size.y; y++)
            for (int z = 0; z < cloth_size.z; z++) {
                const byte3 p = { x, y, z };
                if (getv_MaskOctree(volume, cloth_depth, p)) {
                    volume_cells++;
                    hollow_cells += !getv_VoxelNode(cloth_voxels, cloth_depth, p);
                }
            }
        }
        zox_tst_check(volume_cells > 0 && hollow_cells > 0,
            "[%s] needs a fitting volume and hollow inside (volume [%i], empty [%i])", zox_get_name(cloth.item), volume_cells, hollow_cells);
        // covers its part: wider on x and z, around it
        const byte3 parent_position = zox_getv(parent_slot, PartPosition), parent_size = zox_getv(parent_slot, PartSize);
        const byte3 position = zox_getv(cloth.slot, PartPosition), size = zox_getv(cloth.slot, PartSize);
        zox_log("[tst] [%s] at [%ix%ix%i] size [%ix%ix%i], over [%s] at [%ix%ix%i] size [%ix%ix%i]", zox_get_name(cloth.item),
            position.x, position.y, position.z, size.x, size.y, size.z, zox_get_name(parent_part),
            parent_position.x, parent_position.y, parent_position.z, parent_size.x, parent_size.y, parent_size.z);
        zox_tst_check(size.x >= parent_size.x && size.z >= parent_size.z, "[%s] is thinner than its part", zox_get_name(cloth.item));
        zox_tst_check(position.x <= parent_position.x && position.z <= parent_position.z, "[%s] doesn't wrap its part", zox_get_name(cloth.item));
        zox_tst_check(zox_tst_clothes_starts_at_0(world, cloth.model, 0) && zox_tst_clothes_starts_at_0(world, cloth.model, 2),
            "[%s]'s voxels don't start at 0, it sits off its part", zox_get_name(cloth.item));
        // merged into the body
        const ColorRGBs* colors = zox_get(cloth.model, ColorRGBs);
        int found = 0;
        for (int j = 0; j < colors->length; j++) {
            for (int k = 0; k < body_colors->length; k++) {
                found += color_rgb_equals(colors->value[j], body_colors->value[k]);
            }
        }
        zox_tst_check(found == colors->length, "[%i] of [%s]'s [%i] colours in the body", found, zox_get_name(cloth.item), colors->length);
        if (is_shirt || is_shorts) {
            const byte depth = zox_getv(body, NodeDepth);
            const byte3 body_size = zox_getv(character, BodySize);
            const VoxelNode* voxels = zox_get(body, VoxelNode);
            const BoneNode* parts = zox_get(body, BoneNode);
            byte types[256] = { 0 };
            zox_tst_clothes_part_types(world, chest_slot, types);
            int shirt_voxels = 0, wrong_parts = 0, weighted_air = 0;
            for (int x = 0; x < body_size.x; x++)
            for (int y = 0; y < body_size.y; y++)
            for (int z = 0; z < body_size.z; z++) {
                const byte3 p = { x, y, z };
                const byte value = getv_VoxelNode(voxels, depth, p);
                const byte part = getv_BoneNode(parts, depth, p);
                weighted_air += !value && part != 0;
                if (!value) {
                    continue;
                }
                byte is_cloth = 0;
                for (int j = 0; j < colors->length; j++) {
                    is_cloth |= color_rgb_equals(colors->value[j], body_colors->value[value - 1]);
                }
                if (is_cloth) {
                    const byte type = types[part];
                    shirt_voxels++;
                    wrong_parts += type == zox_slot_lforearm || type == zox_slot_rforearm ||
                        type == zox_slot_lhand || type == zox_slot_rhand ||
                        (is_shorts && (type == zox_slot_lshoulder || type == zox_slot_rshoulder ||
                            type == zox_slot_lbicep || type == zox_slot_rbicep));
                }
            }
            zox_tst_check(shirt_voxels && !wrong_parts, "[%i] of [%i] voxels on [%s] follow a forearm or hand",
                wrong_parts, shirt_voxels, zox_get_name(cloth.item));
            zox_tst_check(!weighted_air, "[%i] empty fitting cells became weighted body voxels", weighted_air);
            if (is_shirt) {
                // the shirt covers the chest's front: each column it has a front cell in (placed from its own model,
                //  its design's gaps skipped), above the shorts' waist and below the neck cut, the body's nearest
                //  voxel is that cell or in front of it (an arm, another layer), not the chest's behind it
                int covered_front = 0, skin_holes = 0;
                for (int x = parent_position.x; x < parent_position.x + parent_size.x; x++)
                for (int y = position.y + 2; y < position.y + size.y - 2; y++) {
                    const int front = zox_tst_clothes_front(world, cloth, x - position.x, y - position.y);
                    if (front < 0) {
                        continue;
                    }
                    // left out beside another part (an arm): the gap the combine keeps between them
                    const int3 shirt_front = { x, y, position.z + front };
                    if (!getv_VoxelNode(voxels, depth, int3_to_byte3(shirt_front)) && zox_tst_clothes_beside_other(parts,
                        depth, body_size, shirt_front, zox_getv(parent_slot, PartIndex))) {
                        continue;
                    }
                    covered_front++;
                    for (int z = body_size.z - 1; z >= 0; z--) {
                        if (!getv_VoxelNode(voxels, depth, (byte3) { x, y, z })) {
                            continue;
                        }
                        // its own cloth behind that cell isn't a hole (its front one left out beside a shoulder)
                        const byte v = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
                        skin_holes += z < position.z + front &&
                            getv_BoneNode(parts, depth, (byte3) { x, y, z }) == zox_getv(parent_slot, PartIndex) &&
                            zox_tst_clothes_letter(world, body_colors->value[v - 1], clothes, count) == 'o';
                        break;
                    }
                }
                zox_tst_check(covered_front > parent_size.x && !skin_holes,
                    "the shirt's front shows [%i] skin holes in [%i] covered cells", skin_holes, covered_front);
            }
            const zox_tst_clothes_placing placing = zox_tst_clothes_placed(world, body, cloth, clothes, count);
            zox_tst_check(placing.landed && !placing.extra,
                "[%s] placed [%i] voxels, [%i] extra of its colours", zox_get_name(cloth.item), placing.expected, placing.extra);
        }
    }
    zox_tst_check(shirts == 1 && shorts == 1 && shoes == 2, "wearing [%i] shirts [%i] shorts [%i] shoes, not 1 1 2", shirts, shorts, shoes);
    // no bones of their own (a hand's fingers are bones of its slot too)
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    if (zox_valid(skeleton) && zox_has(skeleton, BoneLinks)) {
        const BoneLinks* bones = zox_get(skeleton, BoneLinks);
        int cloth_bones = 0;
        for (int i = 0; i < bones->length; i++) {
            const entity slot = zox_valid(bones->value[i]) ? zox_getv(bones->value[i], BoneSlot) : 0;
            cloth_bones += zox_valid(slot) && zox_getv(slot, SlotAnchor) == body_anchor_over;
        }
        zox_tst_check(!cloth_bones, "[%i] of [%i] bones are clothes', they shouldn't have one", cloth_bones, bones->length);
    }
    zox_tst_clothes_skin(world, character, clothes, count, "long arms");
    zox_tst_clothes_log_parts(world, chest_slot);
    zox_tst_clothes_log_body(world, character, clothes, count);
    for (int i = 0; i < count; i++) {
        const byte3 position = zox_getv(clothes[i].slot, PartPosition), size = zox_getv(clothes[i].slot, PartSize);
        if (i == 0 || !zox_has(clothes[i].item, Shoes)) {
            zox_tst_clothes_log_slice(world, character, position.y + size.y / 2, clothes, count);
        }
    }
}

void zox_tsts_clothes(ecs* world) {
    zox_tst_add("clothes", zox_tst_clothes_ready, zox_tst_clothes_check, 160);
    zox_tst_set_game("clothes");
    zox_tst_set_setup("clothes", zox_tst_level_setup, 0);
    zox_tst_set_sweep("clothes", "--block-res", 4, block_depth_limits.y);
}
