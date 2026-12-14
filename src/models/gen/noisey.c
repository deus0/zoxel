

void vnoise3(
    VoxelNode* voctree,
    byte depth,
    byte2 voxel_range,
    byte black_voxel,
    uint* random_state)
{
    byte length = powers_of_two_byte[depth];

    byte3 position;

    for (position.x = 0; position.x < length; position.x++) {
        for (position.y = 0; position.y < length; position.y++) {
            for (position.z = 0; position.z < length; position.z++) {
                if (getv_VoxelNode(voctree, depth, position) == black_voxel) {
                    continue;
                }
                byte value = noise_rand_range(
                    random_state,
                    voxel_range.x,
                    voxel_range.y);
                set_voxel_safe(
                    voctree,
                    depth,
                    position,
                    value);
            }
        }
    }
}

/*void vnoise3(
    VoxelNode* voctree,
    byte depth,
    byte2 voxel_range,
    byte black_voxel)
{
    byte length = powers_of_two_byte[depth];
    byte3 size = byte3_single(length);
    byte3 position;
    for (position.x = 0; position.x < size.x; position.x++) {
        for (position.y = 0; position.y < size.y; position.y++) {
            for (position.z = 0; position.z < size.z; position.z++) {
                // skip outline parts
                if (getv_VoxelNode(voctree, depth, position) == black_voxel) {
                    continue;
                }
                byte value = voxel_range.x + zox_rand() % (voxel_range.y - voxel_range.x);
                set_voxel_safe(
                    voctree,
                    depth,
                    position,
                    value);
            }
        }
    }
}*/
void vnoise3_spray_side(
    VoxelNode* voctree,
    byte depth,
    byte value,
    byte2 penetrations,
    byte direction,
    uint* random_state)
{
    if (depth <= 1) {
        return;
    }

    byte length = powers_of_two_byte[depth];

    if (penetrations.x >= length) {
        penetrations.x = length - 1;
    }

    if (penetrations.y > length) {
        penetrations.y = length;
    }

    byte3 position;

    if (direction == direction_up) {
        for (position.x = 0; position.x < length; position.x++) {
            for (position.z = 0; position.z < length; position.z++) {
                byte penetration = noise_rand_range(
                    random_state,
                    penetrations.x,
                    penetrations.y);

                for (byte p = 0; p < penetration; p++) {
                    if (noise_rand(random_state) % 1000 > 600) {
                        break;
                    }

                    position.y = length - 1 - p;

                    set_VoxelNode(
                        voctree,
                        depth,
                        position,
                        value);
                }
            }
        }
        return;
    }

    if (direction == direction_right || direction == direction_left) {
        for (position.y = 0; position.y < length; position.y++) {
            for (position.z = 0; position.z < length; position.z++) {
                byte penetration = noise_rand_range(
                    random_state,
                    penetrations.x,
                    penetrations.y);

                for (byte p = 0; p < penetration; p++) {
                    if (noise_rand(random_state) % 1000 > 300) {
                        break;
                    }

                    position.x =
                        direction == direction_right ?
                            p :
                            length - 1 - p;

                    set_VoxelNode(
                        voctree,
                        depth,
                        position,
                        value);
                }
            }
        }
        return;
    }

    if (direction == direction_front || direction == direction_back) {
        for (position.y = 0; position.y < length; position.y++) {
            for (position.x = 0; position.x < length; position.x++) {
                byte penetration = noise_rand_range(
                    random_state,
                    penetrations.x,
                    penetrations.y);

                for (byte p = 0; p < penetration; p++) {
                    if (noise_rand(random_state) % 1000 > 300) {
                        break;
                    }

                    position.z =
                        direction == direction_front ?
                            p :
                            length - 1 - p;

                    set_VoxelNode(
                        voctree,
                        depth,
                        position,
                        value);
                }
            }
        }
        return;
    }

    zox_logw(
        "[vnoise3_spray_side] Unsupported direction [%i]",
        direction);
}
