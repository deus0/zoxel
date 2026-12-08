static inline entity parts_slot_bone(ecs* world, entity skeleton, entity slot) {
    const BoneLinks* bones = zox_valid(skeleton) && zox_has(skeleton, BoneLinks) ? zox_get(skeleton, BoneLinks) : NULL;
    for (int i = 0; bones && i < bones->length; i++) {
        if (zox_valid(bones->value[i]) && zox_getv(bones->value[i], BoneSlot) == slot) {
            return bones->value[i];
        }
    }
    return 0;
}

static inline float2 parts_slot_body_position(ecs* world, entity skeleton, entity slot, byte* found) {
    for (entity at = slot; zox_valid(at) && zox_has(at, Slot); at = zox_get_parent(world, at)) {
        const entity bone = parts_slot_bone(world, skeleton, at);
        if (!zox_valid(bone)) {
            continue;
        }
        const float3 centre = zox_getv(bone, BoneCentre);
        float2 position = { centre.x, centre.y };
        if (at != slot && zox_has(slot, SlotAnchor)) {
            const float3 size = zox_getv(bone, BoneSize);
            switch (zox_getv(slot, SlotAnchor)) {
                case body_anchor_left: position.x -= size.x; break;
                case body_anchor_right: position.x += size.x; break;
                case body_anchor_top: position.y += size.y; break;
                case body_anchor_bottom: position.y -= size.y; break;
                default: break;
            }
        }
        *found = 1;
        return position;
    }
    return float2_zero;
}

static inline void parts_nearest_free_cells(const float2* positions, int count, byte2 cells, int* indices) {
    const int capacity = cells.x * cells.y;
    byte used[capacity];
    memset(used, 0, capacity);
    int order[count];
    for (int i = 0; i < count; i++) {
        order[i] = i;
    }
    for (int i = 1; i < count; i++) {
        const int index = order[i];
        int j = i - 1;
        while (j >= 0 && (positions[order[j]].y < positions[index].y ||
            (positions[order[j]].y == positions[index].y && positions[order[j]].x > positions[index].x)))
        {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = index;
    }
    for (int i = 0; i < count; i++) {
        const int index = order[i];
        float best_distance = INFINITY;
        int best = -1;
        for (int cell = 0; cell < capacity; cell++) {
            if (used[cell]) {
                continue;
            }
            const float dx = cell % cells.x - positions[index].x * (cells.x - 1);
            const float dy = cell / cells.x - (1 - positions[index].y) * (cells.y - 1);
            const float distance = dx * dx + dy * dy;
            if (distance < best_distance) {
                best_distance = distance;
                best = cell;
            }
        }
        indices[index] = best >= 0 ? best : index;
        if (best >= 0) {
            used[best] = 1;
        }
    }
}

void parts_slot_cells(ecs* world, entity character, const entity* slots, int count, byte2 cells, int* indices) {
    const entity skeleton = zox_valid(character) ? zox_get_link(world, character, SkeletonLink) : 0;
    float2 positions[count];
    float2 low = { INFINITY, INFINITY }, high = { -INFINITY, -INFINITY };
    byte found = 0;
    for (int i = 0; i < count; i++) {
        positions[i] = parts_slot_body_position(world, skeleton, slots[i], &found);
        low.x = fminf(low.x, positions[i].x);
        low.y = fminf(low.y, positions[i].y);
        high.x = fmaxf(high.x, positions[i].x);
        high.y = fmaxf(high.y, positions[i].y);
    }
    if (!found) {
        for (int i = 0; i < count; i++) {
            indices[i] = i;
        }
        return;
    }
    for (int i = 0; i < count; i++) {
        positions[i].x = high.x > low.x ? (positions[i].x - low.x) / (high.x - low.x) : 0.5f;
        positions[i].y = high.y > low.y ? (positions[i].y - low.y) / (high.y - low.y) : 0.5f;
    }
    parts_nearest_free_cells(positions, count, cells, indices);
}
