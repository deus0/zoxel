// tst: clothes, the player wears the realm's cubey gear: a shirt over the chest, shorts over the hips, a shoe over each foot
//  - each slot (ShirtSlot, ShortsSlot, ShoeSlot) is worn over its part (body_anchor_over) and holds the right item
//  - each piece covers its part: as wide on x and z or wider, its voxels from 0 (else it sits off it), its model has voxels, its colours are merged into the body
//  - its skin (clothes_skin.c), built with its arms and again with an XR wearer's long arms: each piece's vertices weighted
//      to only the parts under it, and posed (arms up, out, a stride, sitting...) they stay on them, no edge stretched
//  - none have a bone of their own; their MaskOctree includes the hollow inside and guides fitting without weighting air
//  - the shirt never follows a forearm or hand; its torso and sleeves use the body volumes they enclose
//  - logs the body from the front and the side, and a slice through each piece from above: S shirt, P shorts, B shoes, o skin
//  - clothes_vr: the same at VR's Block Res 6, where the shorts followed the arms
//  - run: bash bsh/tst.sh clothes (clothes_vr)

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
            if (is_shirt && !zox_has(cloth.item, RippedCloth)) {
                int covered_front = 0, skin_holes = 0;
                // above the shorts' waist, below the neck cut; another clothing layer may cover the front
                for (int x = parent_position.x; x < parent_position.x + parent_size.x; x++)
                for (int y = position.y + 2; y < position.y + size.y - 2; y++) {
                    for (int z = body_size.z - 1; z >= 0; z--) {
                        const byte value = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
                        if (!value) {
                            continue;
                        }
                        covered_front++;
                        // the chest's skin (an arm's in front of it, Block Res 6's shoulders dug into its sides, isn't)
                        skin_holes += zox_tst_clothes_letter(world, body_colors->value[value - 1], clothes, count) == 'o' &&
                            getv_BoneNode(parts, depth, (byte3) { x, y, z }) == zox_getv(parent_slot, PartIndex);
                        break;
                    }
                }
                zox_tst_check(covered_front > parent_size.x && !skin_holes,
                    "the shirt's front shows [%i] skin holes in [%i] covered cells", skin_holes, covered_front);
            }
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

// clothes_vr: the same at VR's Block Res 6 (its bodies a depth finer: the Quest's, where the shorts followed the arms)
void zox_tst_clothes_vr_setup() {
    zox_tst_level_setup();
    block_depth = block_depth_limits.y - 1;
}

void zox_tsts_clothes(ecs* world) {
    zox_tst_add("clothes", zox_tst_clothes_ready, zox_tst_clothes_check, 120);
    zox_tst_set_game("clothes");
    zox_tst_set_setup("clothes", zox_tst_level_setup, 0);
    zox_tst_add("clothes_vr", zox_tst_clothes_ready, zox_tst_clothes_check, 160);
    zox_tst_set_game("clothes_vr");
    zox_tst_set_setup("clothes_vr", zox_tst_clothes_vr_setup, 0);
}
