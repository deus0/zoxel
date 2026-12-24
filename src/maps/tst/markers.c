// tst: map_markers, the other players on a map: where they are from its player, a block as the view draws it
//  (map_marker_system)
//  - bare: a map (its player, terrain at half a block a unit), its body with a view (128 pixels across, 32 texels of 2
//      blocks: 2 pixels a block) and a marker per other player (8 pixels)
//  - others 4 blocks east, 4 north (+z, the map's rows flipped as zox_maps_flip_z), 500 east, 500 east and 250 north
//  - a frame on: east right of the middle, north up or down as flipped, off the map on its edge level with the middle,
//      off it diagonally on its edge the same way; each turned as its character faces (half a turn if flipped)
#define zox_tst_mk_count 4
static entity zox_tst_mk_markers[zox_tst_mk_count];
static const float3 zox_tst_mk_offsets[zox_tst_mk_count] = { { 4, 0, 0 }, { 0, 0, 4 }, { 500, 0, 0 }, { 500, 0, 250 } };
const float zox_tst_mk_scale = 0.5f;
static const float zox_tst_mk_yaw = 0.5f;
const float3 zox_tst_mk_origin = { 10, 3, -20 };

static entity zox_tst_mk_player(ecs* world, float3 position) {
    const entity character = zox_new();
    zox_setv(character, Position3D, position);
    zox_setv(character, Rotation3D, quaternion_from_euler((float3) { 0, zox_tst_mk_yaw, 0 }));
    const entity player = zox_new();
    zox_set_link(world, player, CharacterLink, character);
    return player;
}

// a bare map: its player at the origin, terrain, body and view (128 pixels across, 32 texels of 2 blocks); its body (towns' and dungeons' markers' tests too)
entity zox_tst_mk_map(ecs* world) {
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, zox_tst_mk_scale);
    const entity map = zox_new();
    zox_set_link(world, map, PlayerLink, zox_tst_mk_player(world, zox_tst_mk_origin));
    zox_set_link(world, map, TerrainLink, terrain);
    const entity body = zox_new();
    zox_setv(body, Layer, 1);
    zox_set_parent(world, body, map);
    const entity view = zox_new();
    zox_add(view, MapView);
    zox_setv(view, LayoutSize, int2_single(128));
    zox_setv(view, TextureSize, int2_single(32));
    zox_setv(view, MapBlocksPerTexel, 2);
    zox_set_parent(world, view, body);
    return body;
}

static byte zox_tst_map_markers_ready(ecs* world) {
    if (zox_tst_mk_markers[0]) {
        return 1;
    }
    const entity body = zox_tst_mk_map(world);
    for (int i = 0; i < zox_tst_mk_count; i++) {
        const float3 at = float3_add(zox_tst_mk_origin, float3_scale(zox_tst_mk_offsets[i], zox_tst_mk_scale));
        const entity marker = zox_new();
        zox_add(marker, MapMarker);
        zox_setv(marker, LayoutSize, int2_single(8));
        zox_setv(marker, LayoutPosition, int2_zero);
        zox_setv(marker, LocalRotation2, 0);
        zox_set_link(world, marker, PlayerLink, zox_tst_mk_player(world, at));
        zox_set_parent(world, marker, body);
        zox_tst_mk_markers[i] = marker;
    }
    return 0;
}

static void zox_tst_map_markers_check(ecs* world) {
    const int north = zox_maps_flip_z ? -8 : 8, east = zox_maps_flip_x ? -8 : 8, edge = 64 - 4;
    // diagonal: 1000 by 500 pixels from the middle, fitted to the edge along x: half as far along z
    const int2 expected[zox_tst_mk_count] = { { east, 0 }, { 0, north }, { east > 0 ? edge : -edge, 0 },
        { east > 0 ? edge : -edge, (north > 0 ? edge : -edge) / 2 } };
    const float facing = zox_tst_mk_yaw + (zox_maps_flip_z ? 180 * degrees_to_radians : 0);
    for (int i = 0; i < zox_tst_mk_count; i++) {
        const int2 at = zox_getv(zox_tst_mk_markers[i], LayoutPosition);
        zox_tst_check(abs(at.x - expected[i].x) <= 1 && abs(at.y - expected[i].y) <= 1, "marker [%i] is at [%i %i], not [%i %i]",
            i, at.x, at.y, expected[i].x, expected[i].y);
        const float turned = zox_getv(zox_tst_mk_markers[i], LocalRotation2);
        zox_tst_check(fabsf(turned - facing) < 0.001f, "marker [%i] is turned [%.3f], its character faces [%.3f]", i, turned, facing);
    }
}

void zox_tsts_map_markers(ecs* world) {
    zox_tst_add("map_markers", zox_tst_map_markers_ready, zox_tst_map_markers_check, 10);
    zox_tst_set_setup("map_markers", NULL, 1);
}
