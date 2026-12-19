// XR ghost hands (doc/design/vr.md): where the body's hand can't reach the real one (short arms, a reach past them, an
//  arm removed) a very faint copy of it shows at the controller's grip, its fingers curled as tracked
//  - the hand's own models instanced (its palm's, its finger model a segment each, placed as the body builds them:
//    parts/fun/hand.c hand_segment_place), the body's voxel size, drawn faint (Alpha: rendering3's vox instances)
//  - fades in from xr_ghost_near of a gap to xr_ghost_far, full with no hand on the body
#define xr_ghost_near 0.03f     // metres
#define xr_ghost_far 0.13f
#define xr_ghost_alpha 0.3f
#define xr_ghost_parts (1 + hand_segments)
entity xr_ghosts[2][xr_ghost_parts];    // each hand's: its palm, then its fingers' segments

void xr_ghosts_spawn(ecs* world) {
    for (byte h = 0; h < 2; h++) {
        for (byte k = 0; k < xr_ghost_parts; k++) {
            if (zox_valid(xr_ghosts[h][k])) {
                continue;
            }
            const entity e = zox_ins(world, prefab_renderer_instance);
            zox_set_unique_name(e, "xr_ghost_hand");
            zox_setv(e, Alpha, 0);
            zox_setv(e, Invisible, 1);
            xr_ghosts[h][k] = e;
        }
    }
}

// the hand it shows: the body's (its definition), else its realm's
static entity xr_ghost_part(ecs* world, entity character, entity hand_bone) {
    const entity slot = zox_valid(hand_bone) ? zox_getv(hand_bone, BoneSlot) : 0;
    if (zox_valid(slot)) {  // its slot's gone before its bones, an arm taken off
        const entity part = zox_get_link(world, slot, DataLink);
        const entity definition = zox_valid(part) ? zox_get_link(world, part, PartDefinitionLink) : 0;
        if (zox_valid(definition)) {
            return definition;
        }
    }
    entity_array_d* items = zox_children_collect(world, zox_get_link(world, character, RealmLink), zox_id(Item));
    const entity hand = find_slot_type(world, items->data, items->size, zox_slot_lhand);
    dispose_entity_array_d(items);
    return hand;
}

// its alpha: by the body's palm off the grip (its bones last frame's, carried to the body now), full with none
static float xr_ghost_fade(ecs* world, entity character, entity skeleton, entity hand_bone, float3 grip) {
    if (!zox_valid(hand_bone)) {
        return xr_ghost_alpha;
    }
    const skeleton_now now = skeleton_now_get(world, skeleton);
    const float3 middle = float3_scale(float3_sub(zox_getv(hand_bone, BoneCentre), zox_getv(hand_bone, BonePosition)),
        zox_getv(hand_bone, Scale1));
    const float3 palm = skeleton_now_point(&now, float3_add(zox_getv(hand_bone, Position3D),
        float4_rotate_float3(zox_getv(hand_bone, Rotation3D), middle)));
    const float metres = float3_distance(palm, grip) / xr_body_scale(world, character);
    return xr_ghost_alpha * float_min(1, float_max(0, (metres - xr_ghost_near) / (xr_ghost_far - xr_ghost_near)));
}

// a ghost's part: its model's mesh, at its middle (a vox mesh's centre its chunk's, a voxel vox_model_scale), scaled to
//  the body's voxels
static void xr_ghost_place(ecs* world, entity e, entity item, entity vox, int3 size, float voxel, float3 position,
    float4 rotation, float alpha, float2 light)
{
    const entity mesh = get_max_model_mesh(world, zox_get_link(world, item, ModelLink));
    if (zox_get_link(world, e, InstanceLink) != mesh) {
        zox_set_link(world, e, InstanceLink, mesh);
    }
    zox_getm(e, Position3D)->value = position;
    zox_getm(e, Rotation3D)->value = rotation;
    zox_getm(e, Scale1)->value = voxel * size.y / (zox_getv(vox, ChunkSize).y * vox_model_scale);
    zox_getm(e, Alpha)->value = alpha;
    zox_getm(e, Brightness)->value = light.x;
    zox_getm(e, BlockBrightness)->value = light.y;
    zox_getm(e, Invisible)->value = !zox_valid(mesh);
}

static void xr_ghost_hide(ecs* world, byte hand) {
    for (byte k = 0; k < xr_ghost_parts; k++) {
        if (zox_valid(xr_ghosts[hand][k])) {
            zox_getm(xr_ghosts[hand][k], Invisible)->value = 1;
        }
    }
}

// a hand's ghost this frame: its palm's middle on the grip, turned as the body's hand would be (arm_ik's), each
//  segment from its pivot on the part above (parts' part_bone_pivot) curled as the body's (finger_segment_turn)
void xr_ghost_hand(ecs* world, byte hand, entity character, entity skeleton, entity hand_bone, float3 grip,
    float4 rotation, const float* curls)
{
    const float alpha = xr_ghost_fade(world, character, skeleton, hand_bone, grip);
    const entity part = alpha > 0 && zox_valid(xr_ghosts[hand][0]) ? xr_ghost_part(world, character, hand_bone) : 0;
    const entity finger = zox_valid(part) ? zox_get_child_by_id(world, part, zox_id(ItemVox)) : 0;
    const entity palm_vox = zox_valid(finger) ? item_get_max_depth_vox(world, part) : 0;
    const entity finger_vox = zox_valid(palm_vox) ? item_get_max_depth_vox(world, finger) : 0;
    if (!zox_valid(finger_vox)) {
        xr_ghost_hide(world, hand);
        return;
    }
    const byte left = hand == xr_hand_left;
    const float2 light = { zox_getv(character, Brightness), zox_getv(character, BlockBrightness) };    // lit as the body
    const float voxel = zox_getv(character, BlockScale) * zox_getv(skeleton, Scale1);
    const int3 palm_size = get_item_model_size(world, part, palm_vox);
    const int3 s = get_item_model_size(world, finger, finger_vox);
    float3 centres[xr_ghost_parts], halves[xr_ghost_parts], pivots[xr_ghost_parts], origins[xr_ghost_parts];
    float4 turns[xr_ghost_parts];
    halves[0] = float3_scale(int3_to_float3(palm_size), 0.5f);
    centres[0] = pivots[0] = halves[0];
    origins[0] = grip;
    turns[0] = quaternion_rotate(rotation, ik_hand_rest_to_target(!left));
    xr_ghost_place(world, xr_ghosts[hand][0], part, palm_vox, palm_size, voxel, grip, turns[0], alpha, light);
    for (byte i = 0; i < hand_segments; i++) {
        const byte k = i + 1, f = hand_segment_finger(i), down = hand_segment_index(i);
        const byte up = down ? k - 1 : 0;
        halves[k] = float3_scale(int3_to_float3(s), 0.5f);
        centres[k] = float3_add(int3_to_float3(hand_segment_place(i, int3_zero, palm_size, s, left)), halves[k]);
        pivots[k] = part_bone_pivot(centres[k], halves[k], centres[up], halves[up]);
        origins[k] = float3_add(origins[up], float4_rotate_float3(turns[up], float3_scale(float3_sub(pivots[k], pivots[up]), voxel)));
        turns[k] = quaternion_rotate(turns[up], finger_segment_turn(curls[f], !f && !down, left ? -1 : 1));
        const float3 position = float3_add(origins[k], float4_rotate_float3(turns[k], float3_scale(float3_sub(centres[k], pivots[k]), voxel)));
        xr_ghost_place(world, xr_ghosts[hand][k], finger, finger_vox, s, voxel, position, turns[k], alpha, light);
    }
}
