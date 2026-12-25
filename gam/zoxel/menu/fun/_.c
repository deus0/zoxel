// The menu's halls: a square loop, in blocks (half a metre), laid round the menu camera's place (main_menu_camera_position),
//  where a headset stands: in the hall ahead of it, a metre off its nearer wall
//  - they fit 2 x 2 x 2 chunks, all solid but the halls
#define menu_chunk_depth 4
#define menu_block_scale 0.5f
#define menu_hall_wide 5
#define menu_light_spacing 5
static const int3 menu_halls_min = { -15, -3, -7 };     // their air's corners
static const int3 menu_halls_max = { 1, 1, 9 };

// blocks in from the loop's outside, 0 along its outer walls, menu_hall_wide on in its inner ones, under 0 outside
static inline int menu_halls_in(int3 p) {
    return int_min(int_min(p.x - menu_halls_min.x, menu_halls_max.x - p.x), int_min(p.z - menu_halls_min.z, menu_halls_max.z - p.z));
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

typedef struct {
    byte wall, floor, ceiling, light;
} MenuBlocks;

// the block at a place: glow stones low in the walls, one over the floor so it's lit most, every menu_light_spacing round the loop
static byte menu_block_at(int3 p, const MenuBlocks* blocks) {
    const int in = menu_halls_in(p);
    if (in < 0 || in >= menu_hall_wide) {
        const byte is_face = in == -1 || in == menu_hall_wide;
        return is_face && p.y == menu_halls_min.y + 1 && (p.x + p.z) % menu_light_spacing == 0 ? blocks->light : blocks->wall;
    }
    return p.y < menu_halls_min.y ? blocks->floor : p.y > menu_halls_max.y ? blocks->ceiling : 0;
}

// a chunk's voxels, to be collapsed once copied
static VoxelNode menu_chunk_voxels(int3 chunk, const MenuBlocks* blocks) {
    const int length = octree_size(menu_chunk_depth);
    VoxelNode voxels;
    create_VoxelNode(&voxels);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const int3 p = { chunk.x * length + x, chunk.y * length + y, chunk.z * length + z };
        set_VoxelNode(&voxels, menu_chunk_depth, (byte3) { x, y, z }, menu_block_at(p, blocks));
    }
    optimize_reduce_VoxelNode(&voxels);
    return voxels;
}

// a route's place, in the world: the middle of its block's floor
static inline float3 menu_route_position(byte i) {
    const int3 p = menu_route_place(i);
    return (float3) { (p.x + 0.5f) * menu_block_scale, p.y * menu_block_scale, (p.z + 0.5f) * menu_block_scale };
}
