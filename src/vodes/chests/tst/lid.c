// tst: chest_lid, a chest's lid swings about its hinge (fun/lid.c chest_lid_pose), pure
//  - turned each of 4 ways, at 2 block scales: its hinge (its back bottom edge, in the chest's frame) stays put at
//    every swing, but for its pop (up alone, none shut or open); shut, it's at rest; open, its front edge is over
//    half a block higher than shut and behind its hinge's front
//  - the antithesis: a lid moved off its pose (its hinge a u out) fails the hinge check
//  - run: bash bsh/tst.sh chest_lid
static byte zox_tst_chest_lid_ready(ecs* world) {
    (void) world;
    return 1;
}

// a point of the lid (in the chest's frame, blocks) where it is posed
static inline float3 zox_tst_chest_lid_point(float3 position, float4 rotation, float3 local, float scale) {
    return float3_add(position, float4_rotate_float3(rotation, float3_scale(local, scale)));
}

// how far its hinge is from where it rests, its pop taken off
static inline float zox_tst_chest_lid_hinge_off(float3 rest, float4 rest_rotation, float scale, float swing, float3 nudge) {
    float3 position;
    float4 rotation;
    chest_lid_pose(rest, rest_rotation, scale, swing, &position, &rotation);
    position = float3_add(position, nudge);
    const float t = swing * swing * (3 - 2 * swing);
    position.y -= sinf(t * (float) M_PI) * chest_pop * scale;
    const float3 hinge = zox_tst_chest_lid_point(position, rotation, chest_hinge, scale);
    return float3_distance(hinge, zox_tst_chest_lid_point(rest, rest_rotation, chest_hinge, scale));
}

static void zox_tst_chest_lid_check(ecs* world) {
    (void) world;
    float worst = 0, least_rise = 1000;
    int not_rest = 0, not_behind = 0;
    const float3 front = { 0, chest_hinge.y, 14.0f / 16 - 0.5f };   // its front edge, low
    for (byte d = 0; d < 4; d++) {
        for (byte s = 0; s < 2; s++) {
            const float scale = s ? 0.5f : 1;
            const float3 rest = { 3.5f * scale, -7.5f * scale, 12.5f * scale };
            const float4 rest_rotation = block_direction_rotation(d);
            for (int k = 0; k <= 20; k++) {
                worst = fmaxf(worst, zox_tst_chest_lid_hinge_off(rest, rest_rotation, scale, k / 20.0f, float3_zero));
            }
            float3 position;
            float4 rotation;
            chest_lid_pose(rest, rest_rotation, scale, 0, &position, &rotation);
            not_rest += float3_distance(position, rest) > 0.0001f;
            const float3 shut = zox_tst_chest_lid_point(position, rotation, front, scale);
            chest_lid_pose(rest, rest_rotation, scale, 1, &position, &rotation);
            const float3 open = zox_tst_chest_lid_point(position, rotation, front, scale);
            least_rise = fminf(least_rise, (open.y - shut.y) / scale);
            // behind its hinge: along the chest's front (+z turned), less than the hinge
            const float3 forward = float4_rotate_float3(rest_rotation, (float3) { 0, 0, 1 });
            const float3 hinge = zox_tst_chest_lid_point(rest, rest_rotation, chest_hinge, scale);
            not_behind += (open.x - hinge.x) * forward.x + (open.z - hinge.z) * forward.z > 0;
        }
    }
    zox_log("[tst] [metric] chest_lid hinge off [%f] blocks at worst, its front rises [%.2f] blocks at least", worst, least_rise);
    zox_tst_check(worst < 0.0005f, "its hinge moved [%f] blocks as it swung", worst);
    zox_tst_check(!not_rest, "[%i] lids shut weren't at rest", not_rest);
    zox_tst_check(least_rise > 0.5f, "its front edge rose only [%.2f] blocks open", least_rise);
    zox_tst_check(!not_behind, "[%i] lids open weren't swung back past their hinge", not_behind);
    zox_tst_check(zox_tst_chest_lid_hinge_off(float3_zero, quaternion_identity, 1, 0.5f, (float3) { 0, 0, 1.0f / 16 }) > 0.05f,
        "the hinge check passed a lid off its pose");
}
