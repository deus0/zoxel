// a room for the portal speed runs: a floor and two walls of two blocks built by it on its ground, the player's view
//  turned at a place, its screenshots and the portals' pictures counted (perf_portals, xr_perf_portals)
#define zox_tst_pw_x 12     // the walls: across x, and z, blocks from its feet
#define zox_tst_pw_z 8
int3 zox_tst_pw_feet;

static float3 zox_tst_pw_at(float x, float y, float z, float scale) {
    const int3 f = zox_tst_pw_feet;
    return (float3) { (f.x + x) * scale, (f.y + y) * scale, (f.z + z) * scale };
}

// the player's view turned at a place, 1 once it's drawn so
static byte zox_tst_pw_face(ecs* world, entity character, float3 target) {
    const entity camera = zox_get_link(world, character, CameraLink);
    const float3 way = float3_normalize(float3_sub(target, zox_getv(camera, Position3D)));
    zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(way.x, way.z)));
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { asinf(way.y), is_camera_positive_z ? M_PI : 0, 0 }));
    return float3_dot(float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 }), way) > 0.9999f;
}

static void zox_tst_pw_shoot(const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
}

static int zox_tst_pw_views(ecs* world) {
    int count = 0;
    zox_each_begin(PortalPicture);
        count += zox_valid(zox_get_link(world, e, PortalView));
    zox_each_end();
    return count;
}

// the views with a picture
static int zox_tst_pw_drawn(ecs* world) {
    int count = 0;
    zox_each_begin(PortalPicture);
        count += zox_valid(zox_get_link(world, e, PortalView)) && zox_get(e, PortalPicture)->drawn;
    zox_each_end();
    return count;
}

// a body put somewhere, still
static void zox_tst_pw_put(ecs* world, entity e, float3 at) {
    zox_setv(e, Position3D, at);
    zox_setv(e, Velocity3D, float3_zero);
}

// a floor and two walls, one block each: along x the first's, along z the second's
static void zox_tst_pw_build(ecs* world, entity terrain, entity realm) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    byte kinds[3] = { 0 };
    int found = 0;
    for (int i = 0; i < blocks->length && found < 3; i++) {
        const entity b = blocks->value[i];
        if (zox_valid(b) && !zox_has(b, BlockVox) && !zox_has(b, BlockFiller) && zox_has(b, BlockCollider) &&
            zox_getv(b, BlockCollider) == zox_block_solid) {
            kinds[found++] = i + 1;
        }
    }
    zox_tst_check(found == 3, "the realm has [%i] solid blocks, not 3", found);
    for (int x = -2; x <= zox_tst_pw_x + 1; x++) for (int z = -8; z <= zox_tst_pw_z + 1; z++) for (int y = -1; y < 9; y++) {
        const byte voxel = y < 0 ? kinds[0] : x >= zox_tst_pw_x ? kinds[1] : z >= zox_tst_pw_z ? kinds[2] : 0;
        const int3 f = zox_tst_pw_feet;
        terrain_queue_voxel(world, terrain, (int3) { f.x + x, f.y + y, f.z + z }, voxel, 0);
    }
}

// are the floor and both walls there, the room between them clear, and nothing left to make
static byte zox_tst_pw_built(ecs* world, entity terrain) {
    const float scale = zox_getv(terrain, BlockScale);
    const float3 from = zox_tst_pw_at(4, 1.5f, 1.5f, scale);
    const float3 ends[3] = { zox_tst_pw_at(4, -1, 1.5f, scale), zox_tst_pw_at(zox_tst_pw_x + 1, 1.5f, 1.5f, scale), zox_tst_pw_at(4, 1.5f, zox_tst_pw_z + 1, scale) };
    const float want[3] = { 1.5f * scale, (zox_tst_pw_x - 4) * scale, (zox_tst_pw_z - 1.5f) * scale };
    for (byte i = 0; i < 3; i++) {
        float3 point, normal;
        if (!voxel_ground_ray(world, terrain, from, ends[i], &point, &normal) || fabsf(float3_distance(from, point) - want[i]) > 0.05f) {
            return 0;
        }
    }
    return !zox_tst_terrain_busy(world, terrain);
}
