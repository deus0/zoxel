// The menu's halls: a square loop, in blocks (half a metre), laid round the menu camera's place (main_menu_camera_position),
//  where a headset stands: in the hall ahead of it, a metre off its nearer wall
//  - they fit menu_chunks_min to menu_chunks_max, all solid but the halls
#define menu_chunk_depth 4
#define menu_block_scale 0.5f
#define menu_hall_wide 6
#define menu_light_in 8         // its lights' places, blocks in from each hall's ends: a light's gone 7 blocks on, dark between
#define menu_torch_up 3
#define menu_remains_lit 4      // blocks from a light along its hall
static const int3 menu_chunks_min = { -2, -1, -1 };
static const int3 menu_chunks_max = { 0, 0, 0 };
static const int3 menu_halls_min = { -28, -3, -15 };     // their air's corners
static const int3 menu_halls_max = { 1, 2, 14 };

// its blocks, by their places in its realm's from 1, the order they're spawned in (sys/blocks.c)
enum { menu_wall = 1, menu_floor, menu_ceiling, menu_glow, menu_torch_stood, menu_torch, menu_mossy, menu_vines, menu_debris,
    menu_skull, menu_bones };

// blocks in from the loop's outside, 0 along its outer walls, menu_hall_wide on in its inner ones, under 0 outside
static inline int menu_halls_in(int3 p) {
    return int_min(int_min(p.x - menu_halls_min.x, menu_halls_max.x - p.x), int_min(p.z - menu_halls_min.z, menu_halls_max.z - p.z));
}

static inline byte menu_in_halls(int3 p) {
    const int in = menu_halls_in(p);
    return in >= 0 && in < menu_hall_wide && p.y >= menu_halls_min.y && p.y <= menu_halls_max.y;
}

// a corner of the loop's middle, round it: 0 to 3
static inline int3 menu_halls_corner(byte i) {
    const int half = menu_hall_wide / 2;
    return (int3) { i == 1 || i == 2 ? menu_halls_min.x + half : menu_halls_max.x - half, menu_halls_min.y,
        i == 0 || i == 1 ? menu_halls_min.z + half : menu_halls_max.z - half };
}

// the walk round it, menu_route_length places: each corner cut across, a place before it and one after, so the turn is
//  taken walking (45 degrees at a time)
#define menu_route_length 8
#define menu_corner_cut 2
static inline int3 menu_route_place(byte i) {
    const int3 corner = menu_halls_corner(i / 2), other = menu_halls_corner((i / 2 + (i % 2 ? 1 : 3)) % 4);
    return (int3) { corner.x + menu_corner_cut * ((other.x > corner.x) - (other.x < corner.x)), corner.y,
        corner.z + menu_corner_cut * ((other.z > corner.z) - (other.z < corner.z)) };
}

// the way from a place in the halls to the wall beside it, zero if none is
static int3 menu_wall_beside(int3 p) {
    const byte sides[4] = { direction_left, direction_right, direction_back, direction_front };
    for (byte i = 0; i < 4; i++) {
        const int3 side = move_position(p, sides[i]);
        if (!menu_in_halls(side)) {
            return (int3) { side.x - p.x, 0, side.z - p.z };
        }
    }
    return int3_zero;
}

// how overgrown a place is, 0 to 1 (0.5 its middle): patches a few metres across, walls bare between
static inline float menu_growth(int3 p) {
    return perlin3(p.x, p.y, p.z, 0.16, menu_realm_seed);
}

// a wall's light: each hall has torches by both walls near one end, glow stones in them near the other, so round the
//  loop most take turns
static byte menu_light_at(int3 p, byte along_z) {
    const int at = along_z ? p.z : p.x;
    const int low = (along_z ? menu_halls_min.z : menu_halls_min.x) + menu_light_in;
    const int high = (along_z ? menu_halls_max.z : menu_halls_max.x) - menu_light_in;
    return at == (along_z ? low : high) ? menu_torch : at == (along_z ? high : low) ? menu_glow : 0;
}

// a solid place's block: glow stones low in the walls, one over the floor so it's lit most, moss here and there
static byte menu_solid_at(int3 p) {
    if (p.y < menu_halls_min.y || p.y > menu_halls_max.y) {
        return p.y < menu_halls_min.y ? menu_floor : menu_ceiling;
    }
    const int in = menu_halls_in(p);
    const byte along_z = menu_in_halls((int3) { p.x - 1, p.y, p.z }) || menu_in_halls((int3) { p.x + 1, p.y, p.z });
    if ((in == -1 || in == menu_hall_wide) && p.y == menu_halls_min.y + 1 && menu_light_at(p, along_z) == menu_glow) {
        return menu_glow;
    }
    return menu_growth(p) > 0.55f && position_seed(menu_realm_seed, p) % 3 ? menu_mossy : menu_wall;
}

// a place in the halls beside something vines can hold: not a light
static byte menu_vines_hold(int3 p) {
    for (byte side = 0; side < block_sides_count; side++) {
        const int3 beside = int3_add(p, block_side_way(side));
        if (!menu_in_halls(beside) && menu_solid_at(beside) != menu_glow) {
            return 1;
        }
    }
    return 0;
}

// vines: trails winding on over walls, floor and ceiling alike (where a noise crosses its middle), and where it's
//  overgrown down the walls from the ceiling too, each column its own length
static byte menu_vines_at(int3 p) {
    const float grown = menu_growth(p), trail = perlin3(p.x, p.y, p.z, 0.11, menu_realm_seed + 1);
    if (float_abs(trail - 0.5f) < (p.y == menu_halls_min.y ? 0.02f : 0.035f) + 0.1f * (grown - 0.5f)) {
        return menu_vines_hold(p);
    }
    const uint column = position_seed(menu_realm_seed, (int3) { p.x, 0, p.z });
    const int hang = menu_growth((int3) { p.x, menu_halls_max.y, p.z }) > 0.55f && column % 4 ? 1 + column / 4 % 5 : 0;
    return p.y > menu_halls_max.y - hang && !int3_equals(menu_wall_beside(p), int3_zero) && menu_vines_hold(p);
}

// where someone fell: a skull, its bones round it; most by a light
static byte menu_remains_at(int3 p) {
    byte is_lit = 0;
    for (int i = -menu_remains_lit; i <= menu_remains_lit; i++) {
        is_lit |= menu_light_at((int3) { p.x + i, p.y, p.z }, 0) || menu_light_at((int3) { p.x, p.y, p.z + i }, 1);
    }
    return position_seed(menu_realm_seed + 2, p) % (is_lit ? 25 : 120) == 0;
}

// what lies on the floor where no vines grow: remains, debris where it's bare
static byte menu_floor_at(int3 p) {
    if (menu_remains_at(p)) {
        return menu_skull;
    }
    for (byte i = 0; i < 9; i++) {
        if (menu_remains_at((int3) { p.x + i / 3 - 1, p.y, p.z + i % 3 - 1 }) && position_seed(menu_realm_seed + 3, p) % 3 == 0) {
            return menu_bones;
        }
    }
    return menu_growth(p) < 0.5f && position_seed(menu_realm_seed, p) % 5 == 0 ? menu_debris : 0;
}

// the block at a place: in the halls torches over eye height, vines, then what lies on the floor
static byte menu_block_at(int3 p) {
    if (!menu_in_halls(p)) {
        return menu_solid_at(p);
    }
    const int3 wall = menu_wall_beside(p);
    if (!int3_equals(wall, int3_zero) && p.y == menu_halls_min.y + menu_torch_up && menu_light_at(p, wall.x != 0) == menu_torch) {
        return menu_torch;
    } else if (menu_vines_at(p)) {
        return menu_vines;
    }
    return p.y == menu_halls_min.y ? menu_floor_at(p) : 0;
}

// what a place's vines hold and join
static uint menu_vines_joins(int3 p) {
    byte around[27];
    for (byte i = 0; i < 27; i++) {
        const byte block = menu_block_at((int3) { p.x + i / 9 - 1, p.y + i / 3 % 3 - 1, p.z + i % 3 - 1 });
        around[i] = block == menu_vines ? 2 : (block && block <= menu_ceiling) || block == menu_mossy;
    }
    return block_joins(around);
}

// a new chunk's voxels
static void menu_chunk_voxels(chunk_voxels voxels, int3 chunk, const BlockLinks* blocks) {
    const int length = octree_size(menu_chunk_depth);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const int3 p = { chunk.x * length + x, chunk.y * length + y, chunk.z * length + z };
        const byte block = menu_block_at(p);
        set_chunk_voxel(voxels, menu_chunk_depth, (byte3) { x, y, z }, block ? blocks->value[block - 1] : 0, 0);
    }
    optimize_reduce_VoxelNode(voxels.tree);
}

// a route's place, in the world: the middle of its block's floor
static inline float3 menu_route_position(byte i) {
    const int3 p = menu_route_place(i);
    return (float3) { (p.x + 0.5f) * menu_block_scale, p.y * menu_block_scale, (p.z + 0.5f) * menu_block_scale };
}

// a chunk's torches' and vines' data, to be disposed once copied: a torch held by its wall, vines by all they lie on
static BlockDatas menu_chunk_datas(ecs* world, int3 position, const BlockLinks* blocks) {
    const int length = octree_size(menu_chunk_depth);
    BlockDatas datas = { 0 };
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const int3 p = { position.x * length + x, position.y * length + y, position.z * length + z };
        const byte block = menu_block_at(p);
        if (block == menu_vines) {
            set_block_joins(&datas, (byte3) { x, y, z }, menu_vines_joins(p));
        } else if (block == menu_torch) {
            set_block_data(&datas, (byte3) { x, y, z }, block_place_data(world, blocks->value[block - 1], int3_to_float3(menu_wall_beside(p))));
        }
    }
    return datas;
}
