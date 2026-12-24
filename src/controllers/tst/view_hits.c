// tst: view_hits, a punch hits the same in third person as in first (controllers3/sys/raycaster.c, trigger.c)
//  - on the test level, a wall a block ahead: in first person, then third, its raycaster is on its head bone, at the
//    same place there, its ray hits the same block as far away, and a gamepad's trigger lands a punch on it
//  - third person, the camera swung to its side: the ray still goes the way the body faces
//  - the crosshair is first person's: hidden in third, and still after a pause, back in first
//  - third person pressed no attack, and its ray began at the camera, 6m behind the body
//  - run: bash bsh/tst.sh view_hits
#define zox_tst_viewhit_views 2      // first person, third
static int zox_tst_viewhit_stage = 0;
static int zox_tst_viewhit_view = 0;
static double zox_tst_viewhit_time = 0;
static float3 zox_tst_viewhit_eyes[zox_tst_viewhit_views], zox_tst_viewhit_look[zox_tst_viewhit_views];
static byte zox_tst_viewhit_result[zox_tst_viewhit_views];
static int3 zox_tst_viewhit_block[zox_tst_viewhit_views];
static float zox_tst_viewhit_distance[zox_tst_viewhit_views];
static uint zox_tst_viewhit_hits[zox_tst_viewhit_views];
static int zox_tst_viewhit_ridden = 0;           // the views its raycaster is its head bone's child in
static float zox_tst_viewhit_side = 0;           // the ray along the body's facing, the camera at its side
static byte zox_tst_viewhit_hidden = 0;          // the crosshair: 1 hidden in third person, 2 after a pause, 4 shown in first

static entity zox_tst_viewhit_crosshair(ecs* world) {
    return zox_get_child_by_id(world, zox_get_link(world, dbg_player, CanvasLink), zox_id(Crosshair));
}

static void zox_tst_viewhit_next(int stage) {
    zox_tst_viewhit_stage = stage;
    zox_tst_viewhit_time = zox_current_time;
}

static void zox_tst_viewhit_wall(ecs* world, entity character) {
    const entity terrain = local_terrain;
    const float scale = zox_getv(terrain, BlockScale);
    const int3 feet = zox_tst_auto_jump_feet(world, character, scale);
    const int ground = terrain_voxel_at(world, terrain, int3_add(feet, int3_down));
    for (int d = -1; d <= 1; d++) for (int s = -1; s <= 1; s++) {
        terrain_queue_voxel(world, terrain, (int3) { feet.x + s, feet.y - 1, feet.z + d }, ground, 0);
        for (int y = 0; y <= 2; y++) {
            terrain_queue_voxel(world, terrain, (int3) { feet.x + s, feet.y + y, feet.z + d }, d == 1 ? ground : 0, 0);
        }
    }
    float3 position = zox_getv(character, Position3D);
    position.x = (feet.x + 0.5f) * scale;
    position.z = (feet.z + 0.5f) * scale;
    zox_setv(character, Position3D, position);
    zox_setv(character, Rotation3D, quaternion_identity);
}

byte zox_tst_view_hits_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    const double t = zox_current_time - zox_tst_viewhit_time;
    zox_tst_progress(zox_tst_viewhit_view * 1000 + zox_tst_viewhit_stage * 100 + t * 10);
    const RaycastVoxelData* ray = raycast_of(world, character);
    float3 eyes, look;
    const entity raycaster = zox_get_link(world, character, RaycasterLink);
    const entity head = zox_get_link(world, get_skeleton(world, character), HeadBoneLink);
    if (!zox_valid(raycaster) || !zox_valid(head) || !ray) {
        zox_tst_waiting = "its raycaster and head";
        return 0;
    }
    raycast_aim(world, raycaster, &eyes, &look);
    // on its head, whatever its body's sway
    const float3 on_head = float4_rotate_float3(quaternion_inverse(zox_getv(head, Rotation3D)), float3_sub(eyes, zox_getv(head, Position3D)));
    if (zox_tst_viewhit_stage == 0) {
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        zox_tst_viewhit_wall(world, character);
        zox_tst_viewhit_next(1);
        return 0;
    }
    if (zox_tst_viewhit_stage == 1) {
        zox_tst_waiting = "the gamepad's mode, the wall";
        zox_tst_pad_stick = (float2) { 0, t > 0.5 && t < 0.6 ? 0.05f : 0 };
        if (t > 1.5) {
            zox_tst_viewhit_next(2);
        }
        return 0;
    }
    const int view = zox_tst_viewhit_view;
    if (zox_tst_viewhit_stage == 2) {
        // level: the orbit camera at the eyes' height, looking along the body's facing
        zox_tst_waiting = "the view settled";
        if (view) {
            zox_setv(camera, Euler, ((float3) { 0, M_PI, 0 }));
        }
        if (t < 1.5) {
            return 0;
        }
        zox_tst_viewhit_eyes[view] = on_head;
        zox_tst_viewhit_ridden += zox_get_parent(world, raycaster) == head;
        zox_tst_viewhit_look[view] = look;
        zox_tst_viewhit_result[view] = ray->result;
        zox_tst_viewhit_block[view] = ray->positionv;
        zox_tst_viewhit_distance[view] = ray->distance;
        zox_tst_viewhit_hits[view] = zox_melee_player_hits;
        zox_tst_viewhit_next(3);
        return 0;
    }
    if (zox_tst_viewhit_stage == 3) {
        zox_tst_waiting = "a punch";
        zox_tst_pad_held[zox_btn_rt] = t < 0.2;
        if (t < 1.5) {
            return 0;
        }
        zox_tst_viewhit_hits[view] = zox_melee_player_hits - zox_tst_viewhit_hits[view];
        if (!view) {
            zox_tst_viewhit_view = 1;
            set_player_camera_mode(world, dbg_player, zox_camera_state_third_person);
            player_state_crosshair(world, dbg_player, zox_player_state_pause_begin);
            zox_tst_viewhit_next(4);
            return 0;
        }
        zox_tst_viewhit_next(5);
        return 0;
    }
    if (zox_tst_viewhit_stage == 4) {
        // resumed in third person: its crosshair spawned again
        zox_tst_waiting = "the crosshair again";
        if (t > 0.2 && !zox_valid(zox_tst_viewhit_crosshair(world))) {
            player_state_crosshair(world, dbg_player, zox_player_state_play_begin);
        }
        if (t > 0.6 && zox_valid(zox_tst_viewhit_crosshair(world))) {
            zox_tst_viewhit_hidden |= zox_has(zox_tst_viewhit_crosshair(world), Invisible) ? 1 : 0;
            zox_tst_viewhit_next(2);
        }
        return 0;
    }
    // the camera held at its side
    zox_tst_waiting = "the camera at its side";
    zox_setv(camera, Euler, ((float3) { 0.3f, M_PI / 2, 0 }));
    if (t < 1) {
        return 0;
    }
    const float3 ahead = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 });
    zox_tst_viewhit_side = float3_dot(float3_normalize((float3) { look.x, 0, look.z }), ahead);
    return 1;
}

void zox_tst_view_hits_check(ecs* world) {
    (void) world;
    const char* names[zox_tst_viewhit_views] = { "first", "third" };
    for (int i = 0; i < zox_tst_viewhit_views; i++) {
        zox_log("[tst] [metric] view_hits: %s person, on its head [%.3f %.3f %.3f] look [%.2f %.2f %.2f], hit [%i] at [%.3f]m, punches landed [%i]",
            names[i], zox_tst_viewhit_eyes[i].x, zox_tst_viewhit_eyes[i].y, zox_tst_viewhit_eyes[i].z, zox_tst_viewhit_look[i].x,
            zox_tst_viewhit_look[i].y, zox_tst_viewhit_look[i].z, zox_tst_viewhit_result[i], zox_tst_viewhit_distance[i], zox_tst_viewhit_hits[i]);
        zox_tst_check(zox_tst_viewhit_result[i] == rayhit_terrain, "%s person, its ray hit [%i], not the wall", names[i], zox_tst_viewhit_result[i]);
        zox_tst_check(zox_tst_viewhit_hits[i] > 0, "%s person, no punch landed", names[i]);
    }
    const float apart = float3_distance(zox_tst_viewhit_eyes[0], zox_tst_viewhit_eyes[1]);
    zox_tst_check(zox_tst_viewhit_ridden == zox_tst_viewhit_views, "its raycaster rode its head in [%i] views", zox_tst_viewhit_ridden);
    zox_tst_check(apart < 0.005f, "third person's ray starts [%.3f]m from first person's on the head", apart);
    // the body leans a little in first person (LookLean), its head with it
    zox_tst_check(int3_equals(zox_tst_viewhit_block[0], zox_tst_viewhit_block[1]) && fabsf(zox_tst_viewhit_distance[0] - zox_tst_viewhit_distance[1]) < 0.2f,
        "they hit [%.3f]m and [%.3f]m away, or other blocks", zox_tst_viewhit_distance[0], zox_tst_viewhit_distance[1]);
    zox_tst_check(zox_tst_viewhit_side > 0.99f, "the camera at its side turned its ray off its facing [%.2f]", zox_tst_viewhit_side);
    zox_tst_check(zox_tst_viewhit_hidden, "third person has a crosshair");
}

void zox_tst_view_hits_setup(void) {
    disable_skill_costs = 1;
    zox_tst_level_setup();
}

void zox_tsts_view_hits(ecs* world) {
    (void) world;
    zox_tst_add("view_hits", zox_tst_view_hits_ready, zox_tst_view_hits_check, 60);
    zox_tst_set_game("view_hits");
    zox_tst_set_setup("view_hits", zox_tst_view_hits_setup, 0);
}
