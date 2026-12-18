// tst: door_in_cell, a door's panel stays in its base's cell shut, swinging and open (door_swung about door_hinge)
//  - its panel's corners (its base's x, 2 door_hinge_z thick at its front) swung by door_swung, every 20th of its swing,
//    each direction, read back in its rest's frame: within its cell ([-1, 0] blocks in x and z from its vox's middle)
//  - open it lies along its cell's side; mid swing a corner may pass its cell by under a model voxel (a door its
//    cell's width can't turn in it)
//  - run: bash bsh/tst.sh door_in_cell
byte zox_tst_door_in_cell_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_door_in_cell_check(ecs* world) {
    (void) world;
    const float block = 0.5f;
    const float3 rest = { 3, 2, -5 };
    const float3 hinge = door_hinge(block);
    for (byte direction = 0; direction < 4; direction++) {
        const float4 rest_rotation = block_direction_rotation(direction);
        const float4 back = quaternion_inverse(rest_rotation);
        float out = 0, out_open = 0;
        for (byte i = 0; i <= 20; i++) {
            float3 position;
            float4 rotation;
            door_swung(rest, rest_rotation, hinge, i / 20.0f, &position, &rotation);
            for (byte c = 0; c < 4; c++) {
                const float3 corner = { c & 1 ? 0 : -block, 0, (c & 2 ? 2 * door_hinge_z - 1 : -1) * block };
                const float3 at = float4_rotate_float3(back, float3_sub(float3_add(position, float4_rotate_float3(rotation, corner)), rest));
                const float past = fmaxf(fmaxf(-block - at.x, at.x), fmaxf(-block - at.z, at.z)) / block;
                out = fmaxf(out, past);
                if (i == 20) {
                    out_open = fmaxf(out_open, past);
                }
            }
        }
        zox_tst_check(out_open < 0.001f, "direction [%i]: open, its panel passes its cell by [%.3f] blocks, wants 0",
            direction, out_open);
        zox_tst_check(out < 1 / 16.0f, "direction [%i]: swinging, its panel passes its cell by [%.3f] blocks, wants under 1/16",
            direction, out);
    }
}
