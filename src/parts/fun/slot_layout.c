static inline entity parts_slot_bone(ecs* world, entity skeleton, entity slot) {
    const BoneLinks* bones = zox_valid(skeleton) && zox_has(skeleton, BoneLinks) ? zox_get(skeleton, BoneLinks) : NULL;
    for (int i = 0; bones && i < bones->length; i++) {
        if (zox_valid(bones->value[i]) && zox_getv(bones->value[i], BoneSlot) == slot) {
            return bones->value[i];
        }
    }
    return 0;
}

static float3 parts_anchor_offset(byte anchor, float3 size) {
    switch (anchor) {
        case body_anchor_left: return (float3) { -size.x, 0, 0 };
        case body_anchor_right: return (float3) { size.x, 0, 0 };
        case body_anchor_top: return (float3) { 0, size.y, 0 };
        case body_anchor_bottom: return (float3) { 0, -size.y, 0 };
        case body_anchor_back: return (float3) { 0, 0, -size.z };
        case body_anchor_forward: return (float3) { 0, 0, size.z };
        default: return float3_zero;
    }
}

static float3 parts_slot_body_point(ecs* world, entity skeleton, entity slot, byte* found) {
    // An empty slot's cached position belongs to the previous combined body's origin.
    // Its last size is still useful for placing its placeholder against the current parent.
    if (zox_has(slot, BodySlot) && zox_has(slot, SlotAnchor) && zox_has(slot, PartSize) &&
        !zox_valid(zox_get_link(world, slot, DataLink))) {
        const entity parent = zox_get_parent(world, slot);
        const byte3 last_size = zox_getv(slot, PartSize);
        if (zox_valid(parent) && zox_has(parent, PartPosition) && zox_has(parent, PartSize) &&
            (last_size.x || last_size.y || last_size.z)) {
            const float3 parent_size = byte3_to_float3(zox_getv(parent, PartSize));
            const float3 size = byte3_to_float3(last_size);
            const float3 offset = zox_has(slot, PartOffset) ? int3_to_float3(zox_getv(slot, PartOffset)) : float3_zero;
            const float3 reach = float3_scale(float3_add(parent_size, size), 0.5f);
            const float3 centre = float3_add(byte3_to_float3(zox_getv(parent, PartPosition)), float3_scale(parent_size, 0.5f));
            *found = 1;
            return float3_add(float3_add(centre, offset), parts_anchor_offset(zox_getv(slot, SlotAnchor), reach));
        }
    }
    for (entity at = slot; zox_valid(at) && zox_has(at, Slot); at = zox_get_parent(world, at)) {
        if (zox_has(at, PartPosition)) {
            const byte3 position = zox_getv(at, PartPosition);
            const byte3 size = zox_has(at, PartSize) ? zox_getv(at, PartSize) : byte3_zero;
            if (position.x || position.y || position.z || size.x || size.y || size.z) {
                float3 centre = byte3_to_float3(position);
                centre = float3_add(centre, float3_scale(byte3_to_float3(size), 0.5f));
                if (at != slot && zox_has(slot, SlotAnchor)) {
                    centre = float3_add(centre, parts_anchor_offset(zox_getv(slot, SlotAnchor), byte3_to_float3(size)));
                }
                *found = 1;
                return centre;
            }
        }
        const entity bone = parts_slot_bone(world, skeleton, at);
        if (zox_valid(bone)) {
            float3 centre = zox_getv(bone, BoneCentre);
            if (at != slot && zox_has(slot, SlotAnchor)) {
                centre = float3_add(centre, parts_anchor_offset(zox_getv(slot, SlotAnchor), zox_getv(bone, BoneSize)));
            }
            *found = 1;
            return centre;
        }
    }
    return float3_zero;
}

static void parts_resolve_overlaps(int2* positions, int count, int frame_size, int padding) {
    const int distance = frame_size + padding;
    for (int iteration = 0; iteration < count * count * 16; iteration++) {
        byte changed = 0;
        for (int i = 0; i < count; i++) {
            for (int j = i + 1; j < count; j++) {
                const int dx = positions[j].x - positions[i].x;
                const int dy = positions[j].y - positions[i].y;
                const int overlap_x = distance - abs(dx);
                const int overlap_y = distance - abs(dy);
                if (overlap_x <= 0 || overlap_y <= 0) {
                    continue;
                }
                if (overlap_y < overlap_x) {
                    const int direction = dy > 0 ? 1 : dy < 0 ? -1 : (i & 1 ? 1 : -1);
                    const int first = (overlap_y + 1) / 2;
                    positions[i].y -= direction * first;
                    positions[j].y += direction * (overlap_y - first);
                } else {
                    const int direction = dx > 0 ? 1 : dx < 0 ? -1 : (i & 1 ? 1 : -1);
                    const int first = (overlap_x + 1) / 2;
                    positions[i].x -= direction * first;
                    positions[j].x += direction * (overlap_x - first);
                }
                changed = 1;
            }
        }
        if (!changed) {
            break;
        }
    }
    if (count > 0) {
        int2 low = positions[0], high = positions[0];
        for (int i = 1; i < count; i++) {
            low.x = int_min(low.x, positions[i].x);
            low.y = int_min(low.y, positions[i].y);
            high.x = int_max(high.x, positions[i].x);
            high.y = int_max(high.y, positions[i].y);
        }
        const int2 centre = { (low.x + high.x) / 2, (low.y + high.y) / 2 };
        for (int i = 0; i < count; i++) {
            positions[i].x -= centre.x;
            positions[i].y -= centre.y;
        }
    }
}

static int parts_slot_depth(ecs* world, entity slot) {
    int depth = 0;
    for (entity parent = zox_get_parent(world, slot); zox_valid(parent) && zox_has(parent, Slot); parent = zox_get_parent(world, parent)) {
        depth++;
    }
    return depth;
}

void parts_slot_positions(ecs* world, entity character, const entity* slots, int count, int2 size, int frame_size,
    int padding, float view_angle, int2* positions)
{
    const int capacity = count > 0 ? count : 1;
    const entity skeleton = zox_valid(character) ? zox_get_link(world, character, SkeletonLink) : 0;
    const float4 view_rotation = quaternion_from_axis_angle(float3_up, view_angle);
    float3 points[capacity];
    float3 low = { INFINITY, INFINITY, INFINITY }, high = { -INFINITY, -INFINITY, -INFINITY };
    byte found = 0;
    for (int i = 0; i < count; i++) {
        points[i] = float4_rotate_float3(view_rotation, parts_slot_body_point(world, skeleton, slots[i], &found));
        low.x = fminf(low.x, points[i].x);
        low.y = fminf(low.y, points[i].y);
        low.z = fminf(low.z, points[i].z);
        high.x = fmaxf(high.x, points[i].x);
        high.y = fmaxf(high.y, points[i].y);
        high.z = fmaxf(high.z, points[i].z);
    }
    float2 projected[capacity];
    for (int i = 0; i < count; i++) {
        projected[i] = (float2) { points[i].x, points[i].y };
    }
    const float2 centre = {
        found ? (low.x + high.x) * 0.5f : 0,
        found ? (low.y + high.y) * 0.5f : 0
    };
    const float2 extent = {
        found ? high.x - low.x : 0,
        found ? high.y - low.y : 0
    };
    const int2 span = { int_max(0, size.x - frame_size), int_max(0, size.y - frame_size) };
    float scale = INFINITY;
    if (extent.x > 0) {
        scale = span.x / extent.x;
    }
    if (extent.y > 0) {
        scale = fminf(scale, span.y / extent.y);
    }
    if (!isfinite(scale)) {
        scale = 1;
    }
    // Grow the scrollable diagram uniformly before moving individual frames apart.
    // Sub-voxel separations can still use overlap resolution without ballooning the diagram.
    const float max_scale = scale * 1.5f;
    for (int i = 0; i < count; i++) {
        for (int j = i + 1; j < count; j++) {
            const float distance = fmaxf(fabsf(projected[i].x - projected[j].x),
                fabsf(projected[i].y - projected[j].y));
            if (distance >= 1) {
                scale = fmaxf(scale, fminf(max_scale, (frame_size + padding) / distance));
            }
        }
    }
    int layers[capacity];
    int order[capacity];
    for (int i = 0; i < count; i++) {
        layers[i] = parts_slot_depth(world, slots[i]);
        order[i] = i;
    }
    for (int i = 1; i < count; i++) {
        const int index = order[i];
        int j = i - 1;
        while (j >= 0 && (layers[order[j]] > layers[index] ||
            (layers[order[j]] == layers[index] && (projected[order[j]].y < projected[index].y ||
            (projected[order[j]].y == projected[index].y && projected[order[j]].x > projected[index].x)))))
        {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = index;
    }
    for (int i = 0; i < count; i++) {
        const int index = order[i];
        positions[index] = (int2) {
            (int) roundf((projected[index].x - centre.x) * scale),
            (int) roundf((projected[index].y - centre.y) * scale)
        };
    }
    parts_resolve_overlaps(positions, count, frame_size, padding);
}
