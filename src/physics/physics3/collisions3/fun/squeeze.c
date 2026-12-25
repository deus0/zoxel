// pressed from two sides (a door frame's two edges): two sideways contacts over 60 degrees apart, facing each other
//  (its sides on the edges) or its corner wedged between them (its two front faces, at right angles; met one edge
//  first in short frames, that contact's spin turns it there: tst doorway_wedged)
static inline byte physics3_squeezed(const physics3_push* result, float3 up) {
    for (int i = 0; i < result->count; i++) {
        for (int j = i + 1; j < result->count; j++) {
            if (fabsf(float3_dot(result->normals[i], up)) < 0.7f && fabsf(float3_dot(result->normals[j], up)) < 0.7f &&
                    float3_dot(result->normals[i], result->normals[j]) < 0.5f) {
                return 1;
            }
        }
    }
    return 0;
}

// A body squeezed in a gap it's turned too wide for (a door frame): the least turn about its up, either way up to
//  physics3_turn_max, that fits it there (on the floor: its push up kept) (doc/design/physics.md: it squeezes through); its facing turns it back after
//  - turned toward it by `most` radians at most (physics3_squeeze_rate): all at once it flicked a first person view up to
//    45 degrees in a frame, landing by a wall's corner (tst camera_walk)
#define physics3_turn_step 0.0873f     // 5 degrees
#define physics3_turn_max 9            // steps, 45 degrees
#define physics3_squeeze_rate 1.5f     // radians a second
byte physics3_turn_fit(collider_grid3* grid, float3 position,
        float4 rotation, float3 half, float3 up, float most, float4* turned) {
    for (int k = 1; k <= physics3_turn_max; k++) {
        for (int sign = -1; sign <= 1; sign += 2) {
            const float angle = k * physics3_turn_step;
            const float4 turn = quaternion_rotate(quaternion_from_axis_angle(up, sign * angle), rotation);
            if (!collider_grid3_overlaps(grid, obb_new(position, turn, half), position, collider_cell_solid)) {
                *turned = angle <= most ? turn : quaternion_rotate(quaternion_from_axis_angle(up, sign * most), rotation);
                return 1;
            }
        }
    }
    return 0;
}
