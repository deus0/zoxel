// Portal houses: a town's portal to another (fun/portal_pairs.c), in a building of its own
//  - one room, no door: its front open as wide as its portal's wall, so it's seen from its town
//  - its portal's a doorway's (portal_door_size) on the inside of its back wall, facing its front, standing on its floor
//  - placed and built as a home is (HomeFloor, HomeFacing), but nobody's: no Home, no bed

// its portal's place on its back wall, its middle, and the way it faces, from its house's
static inline float3 portal_house_point(int2 center, byte floor, byte facing, float scale) {
    const int2 back = build_turn(facing, 0, -(portal_house_size / 2)), out = build_turn(facing, 0, 1);
    return (float3) { (center.x + back.x + 0.5f + out.x * 0.5f) * scale, (floor + 2) * scale + portal_door_size.y / 2,
        (center.y + back.y + 0.5f + out.y * 0.5f) * scale };
}

static inline float4 portal_house_rotation(byte facing) {
    const int2 out = build_turn(facing, 0, 1);
    return quaternion_from_normal_up((float3) { out.x, 0, out.y }, float3_up);
}

static inline void build_portal_house(Building* b, const TownHome* h, const HomeBlocks* blocks) {
    *b = (Building) { .center = h->center, .facing = h->facing, .floor = h->floor };
    const int2 half = home_half_local(h);
    const int x = half.x, z = half.y, top = h->height;
    build_box(b, (int3) { -x, 1, -z }, (int3) { x, 1, z }, blocks->floor);
    // its walls, then its room and its front carved out of them
    build_box(b, (int3) { -x, 2, -z }, (int3) { x, top - 1, z }, blocks->wall);
    build_box(b, (int3) { -x + 1, 2, -z + 1 }, (int3) { x - 1, top - 1, z - 1 }, 0);
    build_box(b, (int3) { -1, 2, z }, (int3) { 1, top - 2, z }, 0);
    // a wooden frame round its portal
    build_box(b, (int3) { -2, 2, -z }, (int3) { -2, top - 1, -z }, blocks->roof);
    build_box(b, (int3) { 2, 2, -z }, (int3) { 2, top - 1, -z }, blocks->roof);
    build_box(b, (int3) { -2, top - 1, -z }, (int3) { 2, top - 1, -z }, blocks->roof);
    // its roof, a post up from each corner, and its glow stone, over the room
    build_box(b, (int3) { -x, top, -z }, (int3) { x, top, z }, blocks->roof);
    for (byte i = 0; i < 4; i++) {
        const int3 corner = { i & 1 ? x : -x, top + 1, i & 2 ? z : -z };
        build_box(b, corner, corner, blocks->wall);
    }
    if (blocks->glow) {
        build_box(b, (int3) { 0, top, 0 }, (int3) { 0, top, 0 }, blocks->glow);
    }
    build_home_sign(b, 2, z, "Portal", blocks);
}
