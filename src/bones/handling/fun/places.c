// Where a body's hands go on a thing, from how it lies: round its sides to hold it, on the face to it to push it
#define handling_edge 0.03f             // metres a palm keeps in from an edge
#define handling_one_hand 0.17f         // of its arm's length, half as wide as that one hand holds it

typedef struct { float3 up, right, front; } handling_ways;

static handling_ways handling_ways_get(float4 rotation, float3 up) {
    handling_ways w = { .up = up };
    const float3 front = physics3_flatten(float4_rotate_float3(rotation, float3_forward), up);
    w.front = float3_length(front) > 0.05f ? float3_normalize(front) : float3_forward;
    w.right = float3_cross(w.up, w.front);      // +x
    return w;
}

// a place on it kept in from its edges, its own space
static float3 handling_inset(const obb* box, float3 point, float3 out) {
    const float3 d = float3_sub(point, box->centre);
    float3 on = { float3_dot(d, box->axes[0]), float3_dot(d, box->axes[1]), float3_dot(d, box->axes[2]) };
    for (byte i = 0; i < 3; i++) {
        const float half = float3_axis_value(box->half, i);
        if (fabsf(float3_dot(out, box->axes[i])) < 0.7f) {
            const float room = fmaxf(half - handling_edge, 0);
            *float3_axis(&on, i) = clampf(float3_axis_value(on, i), -room, room);
        } else {
            *float3_axis(&on, i) = float3_dot(out, box->axes[i]) > 0 ? half : -half;
        }
    }
    return on;
}

static inline float3 handling_face_out(const obb* box, float3 out) {
    byte face = 0;
    for (byte i = 1; i < 3; i++) {
        face = fabsf(float3_dot(out, box->axes[i])) > fabsf(float3_dot(out, box->axes[face])) ? i : face;
    }
    float3 local = float3_zero;
    *float3_axis(&local, face) = float3_dot(out, box->axes[face]) < 0 ? -1 : 1;
    return local;
}

// the nearest place on it to a limb's shoulder, a little under it: a push's, a touch's, a mouth's
static void handling_place_front(const obb* box, const handling_limb* limb, float3 up, float3* at, float3* out) {
    const float3 from = float3_sub(limb->rest, float3_scale(up, limb->length * 0.3f));
    float3 point, way;
    obb_surface(box, from, &point, &way);
    *out = handling_face_out(box, way);
    const float3 face = float3_add(float3_add(float3_scale(box->axes[0], out->x), float3_scale(box->axes[1], out->y)), float3_scale(box->axes[2], out->z));
    *at = handling_inset(box, point, face);
}

// its side to this limb, as near the body as its arm likes; too wide to get round, its front
static void handling_place_side(const obb* box, const handling_limb* limb, const handling_ways* ways, float span, float3* at, float3* out) {
    const float side = limb->right ? -1 : 1;
    if (obb_reach(box, ways->right) > span + limb->length * 0.75f) {
        handling_place_front(box, limb, ways->up, at, out);
        return;
    }
    float3 face;
    float3 point = obb_way_out(box, float3_scale(ways->right, side), &face);
    // nearer the body along its side
    const float ahead = float3_dot(float3_sub(point, limb->rest), ways->front);
    //  (wider than its shoulders, by its edge: further along, its forearm would go through the corner)
    const byte wide = obb_reach(box, ways->right) > span;
    point = float3_sub(point, float3_scale(ways->front, wide ? obb_reach(box, ways->front) : fmaxf(0, ahead - limb->length * 0.6f)));
    *out = handling_face_out(box, face);
    *at = handling_inset(box, point, face);
}

// how far a body has to bend for a limb to reach a place: its knees (as far as they're not bent yet) and its upper body
//  together, no more than it needs
#define handling_bend_drop 0.4f         // of its legs' length, how low its knees take it
static float handling_bend(const handling_limb* limb, const handling_ways* ways, float3 hips, float leg, float knees, float3 place) {
    const float3 arm = float3_sub(float3_sub(limb->rest, limb->mouth), hips);
    const float reach = limb->is_head ? 0.02f : limb->length * handling_reach_share;
    float best = 0, nearest = 1e9f;
    for (byte i = 0; i <= 20; i++) {
        const float bend = i / 20.0f;
        const float3 leaned = float4_rotate_float3(quaternion_from_axis_angle(ways->right, bend * handling_bend_lean), arm);
        const float3 rest = float3_add(hips, float3_sub(float3_add(leaned, limb->mouth), float3_scale(ways->up, fminf(bend, knees) * handling_bend_drop * leg)));
        const float left = float3_distance(rest, place);
        if (left <= reach) {
            return bend;
        }
        if (left < nearest - 0.002f) {
            nearest = left;
            best = bend;
        }
    }
    return best;
}
