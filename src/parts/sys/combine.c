ushort max_model_length = 256;

// Returns the vox of a part model, voxels are always at max depth
entity item_get_max_depth_vox(ecs* world, entity part) {
    if (!zox_valid(part)) {
        return 0;
    }
    if (!zox_is_linked_any(world, part, ModelLink)) {
        zox_loge("Part has no Model Link [%s]", zox_get_name(part));
        return 0;
    }
    entity vox = get_model_first(world, zox_get_link(world, part, ModelLink));
    if (!zox_valid(vox)) {
        zox_loge("[player body]: Invalid Part %s Model", zox_get_name(part));
        return 0;
    }
    if (!zox_has(vox, VoxelNode) || !zox_has(vox, NodeDepth)) {
        zox_loge("Part Vox Invalid Components %s Model %s", zox_get_name(part), zox_get_name(vox));
        return 0;
    }
    return vox;
}

// a body's parts as they're combined (its vox's lists), each entry's slot (a hand's fingers: the hand's)
typedef struct {
    CombineList* voxes;
    CombinePositions* positions;
    CombineDepths* depths;
    CombineHeights* heights;    // each entry's height placed (its arms' longer or shorter: arm)
    CombineOver* overs;
    entity_array_d* slots;
    byte3* size;
    byte* max_depth;
    float arm;                  // its upper arms' and forearms' heights by it (its wearer's arm, body_arm_scale)
    float2 build;               // its parts' models nearest it (its character's BodyBuild, fun/build.c), x below 0 none
} body_build;

// a part below 0 moves the grid up that axis to fit it: every entry placed before it, and their slots, 0 past bounds
static inline byte body_build_shift(ecs* world, body_build* b, int3* position) {
    int* p = &position->x;
    for (int a = 0; a < 3; a++) {
        if (p[a] >= 0) {
            continue;
        }
        const int boost = -p[a];
        byte* size = &b->size->x;
        if (size[a] + boost >= max_model_length) {
            return 0;
        }
        p[a] = 0;
        size[a] += boost;
        for (uint k = 0; k < b->positions->length; k++) {
            (&b->positions->value[k].x)[a] += boost;
            const entity slot = b->slots->data[k];
            if (zox_getv(slot, PartIndex) == k + 1) {
                (&zox_getm(slot, PartPosition)->value.x)[a] += boost;
            }
        }
    }
    return 1;
}

// an entry onto the body at position (shifted to fit), the body grown round it; 0 if it doesn't fit
static inline byte body_build_add(ecs* world, body_build* b, entity slot, entity vox, byte depth, byte over, int3* position,
    int3 size)
{
    const int3 upper = int3_add(*position, size);
    if (upper.x >= max_model_length || upper.y >= max_model_length || upper.z >= max_model_length ||
        !body_build_shift(world, b, position)) {
        zox_logw("Part [%s] past the body's bounds", zox_get_name(vox));
        return 0;
    }
    b->size->x = int_max(b->size->x, position->x + size.x);
    b->size->y = int_max(b->size->y, position->y + size.y);
    b->size->z = int_max(b->size->z, position->z + size.z);
    // a deeper grid once the body's past it
    if (int_max(b->size->x, int_max(b->size->y, b->size->z)) >= octree_size(*b->max_depth)) {
        *b->max_depth = *b->max_depth + 1;
    }
    add_to_CombineOver(b->overs, over);
    add_to_CombineList(b->voxes, vox);
    add_to_CombinePositions(b->positions, int3_to_byte3(*position));
    add_to_CombineDepths(b->depths, depth);
    add_to_CombineHeights(b->heights, size.y);
    entity_array_d_add(b->slots, slot);
    return 1;
}

// a hand's fingers (fun/hand.c, hand_segment_place) after its palm, sized by their model and the palm, a gap between
//  (fingers too close, at a low depth, lose the voxels touching); the thumb on the palm's front (beside the palm it
//  widened the body's collider, Bounds3D: XR's lean walked the body, tst xr_body)
static void body_build_fingers(ecs* world, body_build* b, entity slot, entity hand) {
    const entity finger = hand_finger_item(world, hand);
    const entity vox = item_get_max_depth_vox(world, finger);
    const byte palm_entry = zox_getv(slot, PartIndex) - 1;
    if (!zox_valid(vox) || !zox_has(vox, ChunkSize) || palm_entry >= b->positions->length) {
        return;
    }
    const int3 s = get_item_model_size(world, finger, vox);
    const int3 palm_size = byte3_to_int3(zox_getv(slot, PartSize));
    const byte outside_low = zox_getv(slot, SlotType) == zox_slot_lhand;    // anchored left, down from the chest's low x
    for (byte i = 0; i < hand_segments; i++) {
        const int3 palm = byte3_to_int3(b->positions->value[palm_entry]);
        int3 p = hand_segment_place(i, palm, palm_size, s, outside_low);
        body_build_add(world, b, slot, vox, get_item_model_depth(world, finger, vox), 0, &p, s);
    }
}

// an entry's parent entry + 1: its slot's parent slot's; a finger's segment (fun/hand.c) its palm's, or the segment above's
static inline byte body_entry_parent(ecs* world, entity slot, int k) {
    const byte own = zox_has(slot, PartIndex) ? zox_getv(slot, PartIndex) : 0;
    if (own && own != k + 1) {
        return hand_segment_index(k - own) ? k : own;
    }
    const entity parent_slot = zox_get_parent(world, slot);
    return zox_valid(parent_slot) && zox_has(parent_slot, PartIndex) ? zox_getv(parent_slot, PartIndex) : 0;
}

// NOTE: Recursively add parts to the body
void build_body_parts(ecs *world, entity slot, body_build* b, byte dbg_log) {
    entity part = zox_get_link(world, slot, DataLink);
    byte anchor = zox_getv(slot, SlotAnchor);
    // none until it's placed (a part removed, or out of bounds)
    if (zox_has(slot, PartIndex)) {
        PartIndex* part_reset = zox_getm(slot, PartIndex);
        part_reset->value = 0;
    }
    // drawn (a sword out in the hand): not on the body
    if (!zox_valid(part) || zox_has(slot, SlotDrawn)) {
        return;
    }
    if (!zox_has(part, MaxRenderDepth)) {
        zox_loge("Part [%s] has no MaxRenderDepth", zox_get_name(part));
        return;
    }
    byte part_max_depth = zox_getv(part, MaxRenderDepth);
    // Get Vox: the one of its body's build
    entity vox = part_build_model(world, item_get_max_depth_vox(world, part), b->build);
    if (!zox_valid(vox)) {
        zox_loge("Part [%s] has Invalid Vox", zox_get_name(part));
        return;
    }
    if (!zox_has(vox, ChunkSize)) {
        zox_loge("Part [%s]'s Vox [%s] has no ChunkSize", zox_get_name(part), zox_get_name(vox));
        return;
    }
    // NOTE: Parts are sampled at the parts depth, models only hold max depth voxels
    byte part_depth = get_item_model_depth(world, part, vox);
    int3 part_size = get_item_model_size(world, part, vox);
    if (b->arm != 1 && zox_has(part, ArmPart) && !zox_has(part, Shoulder)) {
        part_size.y = int_max(1, (int) roundf(part_size.y * b->arm));
    }
    if (part_max_depth > *b->max_depth) {
        *b->max_depth = part_max_depth;
    }
    // Get Parent Data
    entity parent_slot = zox_get_parent(world, slot);
    byte3 parent_position = parent_slot > 0 && zox_has(parent_slot, PartPosition) ? zox_getv(parent_slot, PartPosition) : byte3_zero;
    int3 parent_size = parent_slot > 0 && zox_has(parent_slot, PartSize) ? byte3_to_int3(zox_getv(parent_slot, PartSize)) : int3_zero;
    // Calculate Placement Position
    // set part position to parent
    int3 offset = zox_has(slot, PartOffset) ? zox_getv(slot, PartOffset) : int3_zero;
    const byte flipped = zox_has(slot, SlotFlipped);
    // moved by its own offset from there (a helm down over the head), its blueprint's voxels in the body's, turned
    //  over with it hung upside down (a sword's grip then at the slot's place)
    if (zox_has(part, ItemOffset)) {
        const int3 own = zox_getv(part, ItemOffset);
        offset = int3_add(offset, (int3) { gear_blueprint_to_body(own.x),
            gear_blueprint_to_body(flipped ? -own.y : own.y), gear_blueprint_to_body(own.z) });
    }
    // gear on a part (not over it: clothes fit their grid) placed by its voxels, not its grid (a sword's grid starts at
    //  0, its blade in its middle: it hung 5 voxels to the side and 4 off the back); its grid's whole put at the corner's
    //  offset
    // clothes over a part of another build stretched across with it (fitted to its first: an average one), as the
    //  combine places them (chunks3's combine_over_size)
    if (anchor == body_anchor_over) {
        const entity covered = zox_get_parent(world, slot);
        const byte entry = zox_valid(covered) && zox_has(covered, PartIndex) ? zox_getv(covered, PartIndex) : 0;
        part_size = combine_over_size(world, entry && entry - 1 < b->voxes->length ? b->voxes->value[entry - 1] : 0,
            part_size);
    }
    const int3 grid_size = part_size;
    int3 grid_low = int3_zero;
    int3 low, high;
    if (zox_has(slot, EquipSlot) && anchor != body_anchor_over && vox_filled_bounds(world, vox, &low, &high)) {
        const byte shift = zox_getv(vox, NodeDepth) > part_depth ? zox_getv(vox, NodeDepth) - part_depth : 0;
        low = (int3) { low.x >> shift, low.y >> shift, low.z >> shift };
        high = (int3) { high.x >> shift, high.y >> shift, high.z >> shift };
        if (flipped) {
            const int top = grid_size.y - 1 - low.y;
            low.y = grid_size.y - 1 - high.y;
            high.y = top;
        }
        grid_low = low;
        part_size = int3_add(int3_sub(high, low), int3_single(1));
    }
    int3 part_position = int3_add(byte3_to_int3(parent_position), offset);
    // Anchor position from parent: on its side, centred across the others (clothes over it from its bottom up)
    const int3 centred = int3_add(part_position, (int3) { (parent_size.x - part_size.x) / 2, (parent_size.y - part_size.y) / 2,
        (parent_size.z - part_size.z) / 2 });
    if (anchor == body_anchor_core) {
        *b->size = int3_to_byte3(part_size);
    } else if (anchor == body_anchor_top) {
        part_position = (int3) { centred.x, part_position.y + parent_size.y, centred.z };
    } else if (anchor == body_anchor_right) {
        part_position = (int3) { part_position.x + parent_size.x, centred.y, centred.z };
    } else if (anchor == body_anchor_forward) {
        part_position = (int3) { centred.x, centred.y, part_position.z + parent_size.z };
    } else if (anchor == body_anchor_bottom) {
        part_position = (int3) { centred.x, parent_position.y + offset.y - part_size.y, centred.z };
    } else if (anchor == body_anchor_left) {
        part_position = (int3) { parent_position.x + offset.x - part_size.x, centred.y, centred.z };
    } else if (anchor == body_anchor_back) {
        part_position = (int3) { centred.x, centred.y, parent_position.z + offset.z - part_size.z };
    } else if (anchor == body_anchor_over) {
        part_position = (int3) { centred.x, part_position.y, centred.z };
    }
    int3 grid_position = int3_sub(part_position, grid_low);
    // clothes with a model a build are fitted to it, not stretched (gear_builds_spawn)
    const byte fitted = anchor == body_anchor_over && part_build_group(world, vox) ? combine_fitted : 0;
    if (!body_build_add(world, b, slot, vox, part_depth, (anchor == body_anchor_over ? combine_over : 0) |
        (flipped ? combine_flipped : 0) | fitted, &grid_position, grid_size)) {
        return;
    }
    part_position = int3_add(grid_position, grid_low);   // shifted to fit with the rest
    // the slot keeps its entry (its bone maps to it, CombineBones)
    zox_getm(slot, PartPosition)->value = int3_to_byte3(part_position);
    zox_getm(slot, PartSize)->value = int3_to_byte3(part_size);
    zox_getm(slot, PartIndex)->value = b->positions->length;
    body_build_fingers(world, b, slot, part);
    if (dbg_log) {
        zox_log("Combining Part [%s] a[%i] at [%ix%ix%i] size [%ix%ix%i]", zox_get_name(vox), anchor,
            part_position.x, part_position.y, part_position.z, part_size.x, part_size.y, part_size.z);
    }
    // Recursive add
    entity slots[zox_children_capacity];
    uint length = zox_get_children_by_id(world, slot, slots, zox_children_capacity, zox_id(Slot));
    // clothes (anchor over) last: later parts are drawn over earlier ones, so a shirt's sleeves cover the shoulders
    for (byte clothes = 0; clothes < 2; clothes++) {
        for (uint k = 0; k < length; k++) {
            entity child_slot = slots[k];
            if ((zox_getv(child_slot, SlotAnchor) == body_anchor_over) != clothes) {
                continue;
            }
            build_body_parts(world, child_slot, b, dbg_log);
        }
    }
}

// TODO: The placement should know the Position + Size of the vox we are attaching to
// for now just set vox, later we spawn item and set it from BodyDirty
// TODO: When Combining a part, remember where the parent position is, add them in recursively instead of the flat way atm
// NOTE: Combines into the characters child vox (VoxLink), each child vox belongs to one character
// an item's model still generating (model_graph_run adds Generating, its run removes it as it ends), or any of its
//  builds' (fun/build.c)
static inline byte item_model_generating(ecs* world, entity item) {
    if (!zox_valid(item) || !zox_is_linked_any(world, item, ModelLink)) {
        return 0;
    }
    return part_builds_generating(world, get_model_first(world, zox_get_link(world, item, ModelLink)));
}

// whether a part on the body, or under it, has a model still generating (its ChunkSize not set yet: a shirt
//  read then was the whole octree's size, centred over the chest it sat flush with its back, 2026-11-14)
byte body_parts_generating(ecs* world, entity slot) {
    // a hand's finger model too (fun/hand.c): its ChunkSize still the whole octree's, its fingers were 16 voxels a
    //  segment and the body shrank to fit them (tst xr_lean)
    const entity part = zox_get_link(world, slot, DataLink);
    if (item_model_generating(world, part) || item_model_generating(world, hand_finger_item(world, part))) {
        return 1;
    }
    entity slots[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, slot, slots, zox_children_capacity, zox_id(Slot));
    for (uint k = 0; k < length; k++) {
        if (body_parts_generating(world, slots[k])) {
            return 1;
        }
    }
    return 0;
}

// a body's height without one of its own (a character's HeightFloat, metres): an average person's, xr_player_height's
//  default; a block's a metre (default_vox_scale units)
#define body_height_metres 1.7f

// a body as tall as its character (metres): all its voxels scaled to it (the scale its BlockScale takes), its gear (a
//  hat) not counted; a world unit is octree_size(body_limb_depth() + 2) of its voxels at 1
float body_parts_fit_scale(ecs* world, const CombinePositions* positions, const CombineHeights* heights,
    const entity_array_d* slots, float metres)
{
    const float height = metres * default_vox_scale * octree_size(body_limb_depth() + 2);
    int top = 0;
    for (int k = 0; k < positions->length; k++) {
        if (!zox_has(slots->data[k], EquipSlot)) {
            top = int_max(top, positions->value[k].y + heights->value[k]);
        }
    }
    return top ? height / top : 1;
}

// a slot's part's middle as placed (PartPosition, PartSize: the body's voxels)
static inline float3 body_slot_middle(ecs* world, entity slot) {
    return float3_add(byte3_to_float3(zox_getv(slot, PartPosition)), float3_scale(byte3_to_float3(zox_getv(slot, PartSize)), 0.5f));
}

// the scale its upper arms and forearms take for an arm metres long, its shoulder's middle to its palm's (the grip, as
//  its bones' pivot to middle: tst arm_length) at the fit it's built to (fit world units a body voxel's octree_size)
float body_arm_scale(ecs* world, const body_build* b, float fit, float metres) {
    for (int k = 0; k < b->positions->length; k++) {
        const entity hand = b->slots->data[k];
        const entity part = zox_get_link(world, hand, DataLink);
        if (!zox_valid(part) || !zox_has(part, Hand) || k != zox_getv(hand, PartIndex) - 1) {
            continue;
        }
        // up its arm to its shoulder, its upper arm's and forearm's heights
        float stretched = 0;
        entity slot = zox_get_parent(world, hand);
        while (zox_valid(slot) && zox_has(slot, PartIndex)) {
            const entity arm = zox_get_link(world, slot, DataLink);
            if (zox_valid(arm) && zox_has(arm, Shoulder)) {
                const float3 off = float3_sub(body_slot_middle(world, slot), body_slot_middle(world, hand));
                const float want = metres * default_vox_scale * octree_size(body_limb_depth() + 2) / fit;
                const float down = sqrtf(float_max(0, want * want - off.x * off.x - off.z * off.z));
                return stretched > 0 ? float_min(2, float_max(0.5f, 1 + (down - off.y) / stretched)) : 1;
            }
            if (zox_valid(arm) && zox_has(arm, ArmPart)) {
                stretched += zox_getv(slot, PartSize).y;
            }
            slot = zox_get_parent(world, slot);
        }
    }
    return 1;
}

// the body's lists built again from its chest
static void body_build_run(ecs* world, body_build* b, entity chest_slot, byte dbg_log) {
    *b->max_depth = 0;
    *b->size = byte3_zero;
    resize_CombineList(b->voxes, 0);
    resize_CombinePositions(b->positions, 0);
    resize_CombineDepths(b->depths, 0);
    resize_CombineHeights(b->heights, 0);
    resize_CombineOver(b->overs, 0);
    b->slots->size = 0;
    build_body_parts(world, chest_slot, b, dbg_log);
}

void body_combine_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BodyDirty);
    zox_sys_out(BodySize);
    zox_sys_out(BlockScale);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(BodyDirty, body_dirty);
        zox_sys_o(BodySize, body_size);
        zox_sys_o(BlockScale, block_scale);
        if (body_dirty->value != zox_generate_body_combine) {
            continue;
        }
        // NOTE: Waits for the vox to spawn
        entity vox = zox_get_link(world, e, VoxLink);
        if (!zox_valid(vox) || !zox_has(vox, CombineList)) {
            continue;
        }
        entity chest_slot = zox_get_child_by_id(world, e, zox_id(Body));
        if (!zox_valid(chest_slot)) {
            continue;
        }
        // its parts' and clothes' models all generated first, else their sizes are wrong (tried again next frame)
        if (body_parts_generating(world, chest_slot)) {
            continue;
        }
        // its last combine still pending (CombineVox on it, or combine_vox_system's removal of it not merged yet):
        //  waits for it. Asked again in the frame it combined, the removal (queued in the same stage, no merge between)
        //  could land after the add, the new list never combined: the second coop player's clothes rebuilt its bones
        //  but not its voxels, its body drawn deformed (tst split_screen_game)
        if (zox_has(vox, CombineVox)) {
            continue;
        }
        byte max_depth = 0;
        entity_array_d* slots_used = create_entity_array_d(1);
        body_build build = { zox_getm(vox, CombineList), zox_getm(vox, CombinePositions), zox_getm(vox, CombineDepths),
            zox_getm(vox, CombineHeights), zox_getm(vox, CombineOver), slots_used, &body_size->value, &max_depth, 1,
            zox_has(e, BodyBuild) ? zox_getv(e, BodyBuild) : (float2) { -1, -1 } };
        body_build_run(world, &build, chest_slot, dbg_log);
        const float fit = body_parts_fit_scale(world, build.positions, build.heights, slots_used,
            zox_has(e, HeightFloat) ? zox_getv(e, HeightFloat) : body_height_metres);
        // its arms built again to its arm's length, with one (its height is its legs', chest's and head's: the fit holds)
        build.arm = zox_has(e, ArmLength) ? body_arm_scale(world, &build, fit, zox_getv(e, ArmLength)) : 1;
        if (fabsf(build.arm - 1) > 0.01f) {
            body_build_run(world, &build, chest_slot, dbg_log);
        }
        // each entry's parent entry, joined parts may touch (combine_vox_system)
        CombineParents* parents = zox_getm(vox, CombineParents);
        resize_CombineParents(parents, 0);
        for (int k = 0; k < slots_used->size; k++) {
            add_to_CombineParents(parents, body_entry_parent(world, slots_used->data[k], k));
        }
        dispose_entity_array_d(slots_used);
        // NOTE: Keep at consistent scale
        // TODO: We should make this same scale as npcs
        block_scale->value = fit / octree_size(body_limb_depth() + 2);
        body_dirty->value = zox_generate_body_bones;
        zox_setm(vox, NodeDepth, max_depth);
        zox_setm(vox, BlockScale, block_scale->value);
        zox_add(vox, CombineVox);
        // NOTE: Render at the depth for our chunks distance, like chunk_entities_lod_system
        zox_setv(e, MaxRenderDepth, max_depth);
        byte distance = 0;
        if (zox_is_linked_any(world, e, ChunkLink)) {
            entity chunk = zox_get_link(world, e, ChunkLink);
            if (zox_valid(chunk) && zox_has(chunk, RenderDistance)) {
                distance = zox_getv(chunk, RenderDistance);
            }
        }
        byte render_depth = camera_distance_to_npc_render_depth(distance, max_depth);
        if (zox_getv(e, RenderDepth) != render_depth) {
            zox_setm(e, RenderDepth, render_depth);
            zox_setv(e, RenderDepthDirty, zox_dirty_trigger);
        }
        if (dbg_log) {
            zox_log("Body [%s] Depth [%i] Scale [%f]", zox_get_name(e), max_depth, block_scale->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(body_combine_system);
