// tst: control_set, the control pipe's /set changes a setting as the terminal's does (terminal_command): /set fog 0.25
//  sets the Fog setting, then it's set back
static byte zox_tst_control_set_ready(ecs* world) {
    static int step;
    static float original;
    const entity fog = zox_valid(main_app) ? zox_get_child_by_id(world, main_app, zox_id(SettingFog)) : 0;
    if (!fog) {
        zox_tst_waiting = "the Fog setting";
        return 0;
    }
    if (step == 0) {
        original = zox_getv(fog, SettingFloat);
        char line[] = "/set fog 0.25";
        control_run(world, 0, line);
    }
    if (++step < 5) {
        return 0;
    }
    zox_tst_check(fabsf(zox_getv(fog, SettingFloat) - 0.25f) < 0.0001f, "the pipe's /set fog 0.25 left it [%.3f]", zox_getv(fog, SettingFloat));
    char restore[64];
    snprintf(restore, sizeof(restore), "/set fog %f", original);
    control_run(world, 0, restore);
    return 1;
}

// tst: control_near, the pipe's near and target in a start home (xr_door's): near door gives its door's heading and pitch,
//  the head turned so (head yaw pitch, the hands lost: the head's ray cast) puts its ray on the door, target names it
static int zox_tst_cn_stage = 0, zox_tst_cn_frames = 0;
static byte zox_tst_cn_listed = 0, zox_tst_cn_aimed = 0, zox_tst_cn_named = 0;

// near door's first line: the door at the home's door, its heading and pitch (degrees) turned to radians
static byte zox_tst_cn_near(ecs* world, float3* euler) {
    char found[1100] = "";
    control_near(world, zox_players[0], "door 6", found, sizeof(found));
    zox_log("[tst] control_near: [%s]", found);
    int3 at;
    float yaw, pitch;
    if (sscanf(found, "near %*s [%i %i %i] yaw %*f heading %f pitch %f", &at.x, &at.y, &at.z, &yaw, &pitch) != 5) {
        return 0;
    }
    *euler = float3_scale((float3) { pitch, yaw, 0 }, (float) M_PI / 180);
    return int3_equals(at, zox_tst_xr_door_at);
}

static byte zox_tst_control_near_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    if (!zox_valid(character) || !zox_valid(xr_camera) || !zox_valid(local_terrain)) {
        zox_tst_waiting = "the player's character";
        return 0;
    }
    const int f = ++zox_tst_cn_frames;
    zox_tst_progress(zox_tst_cn_stage * 1000 + f);
    if (zox_tst_cn_stage == 0) {
        zox_tst_waiting = "the start home";
        xr_sim_script_lost = 1;
        if (f > 30 && zox_tst_xr_door_home(world, character)) {
            zox_tst_cn_stage++;
            zox_tst_cn_frames = 0;
        }
        return f > 600;
    }
    // the head turned in the room first, the body following it, so its facing isn't the room's: the heading still is
    if (zox_tst_cn_stage == 1 && f == 1) {
        xr_script_head_euler = (float3) { 0, 1.2f, 0 };
    }
    if (zox_tst_cn_stage == 1 && f == 90) {
        zox_tst_cn_listed = zox_tst_cn_near(world, &xr_script_head_euler);
        zox_tst_cn_stage++;
        zox_tst_cn_frames = 0;
        return !zox_tst_cn_listed;
    }
    if (zox_tst_cn_stage == 2 && f == 30) {
        zox_tst_cn_aimed = zox_tst_xr_door_aimed(world, character);
        char rays[600] = "", expected[64];
        control_rays_reply(world, zox_players[0], rays, sizeof(rays));
        snprintf(expected, sizeof(expected), "[%i %i %i]", zox_tst_xr_door_at.x, zox_tst_xr_door_at.y, zox_tst_xr_door_at.z);
        const char* head = strstr(rays, "head ray on ");
        zox_log("[tst] control_near: target [%s]", head ? head : "no head ray");
        zox_tst_cn_named = head && control_name_has(head, "door") && strstr(head, expected);
        xr_sim_script_lost = 0;
        xr_script_head_euler = float3_zero;
        return 1;
    }
    return 0;
}

static void zox_tst_control_near_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_cn_listed, "near door didn't list the home's door first");
    zox_tst_check(zox_tst_cn_aimed, "the head turned to near door's heading and pitch isn't on the door");
    zox_tst_check(zox_tst_cn_named, "target doesn't name the door the head's ray is on");
}

// tst: control_goto_door (the simulator), goto door from outside the start home's door walks to it and faces it;
//  control_goto_npc (desktop, the test level), goto villager follows a villager walking off till beside it
//  - run: bash bsh/tst.sh control_goto_door, bash bsh/tst.sh control_goto_npc
int zox_tst_cg_stage = 0;
int zox_tst_cg_frames = 0;
char zox_tst_cg_said[200];

// goto, then its steps (as the pipe's each frame) till it replies its end
static byte zox_tst_cg_walk(ecs* world, const char* word) {
    const int f = ++zox_tst_cg_frames;
    if (f == 1) {
        char started[200] = "";
        control_goto(world, zox_players[0], word, started, sizeof(started));
        zox_log("[tst] control_goto: [%s]", started);
        return !control_go.on;
    }
    const char* said = control_goto_step(world, zox_players[0]);
    if (said) {
        snprintf(zox_tst_cg_said, sizeof(zox_tst_cg_said), "%s", said);
        zox_log("[tst] control_goto: [%s]", said);
        return 1;
    }
    return 0;
}

static byte zox_tst_control_goto_door_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    if (!zox_valid(character) || !zox_valid(local_terrain)) {
        zox_tst_waiting = "the player's character";
        return 0;
    }
    zox_tst_progress(zox_tst_cg_stage * 10000 + zox_tst_cg_frames);
    if (zox_tst_cg_stage == 0) {
        zox_tst_waiting = "the start home";
        if (++zox_tst_cg_frames > 30 && zox_tst_xr_door_home(world, character)) {
            // six blocks out from the door, the other side
            const float3 at = zox_getv(character, Position3D);
            const float scale = zox_getv(local_terrain, BlockScale);
            const float3 door = float3_scale(float3_add(int3_to_float3(zox_tst_xr_door_at), float3_single(0.5f)), scale);
            const float3 out = float3_scale(float3_normalize((float3) { door.x - at.x, 0, door.z - at.z }), 6 * scale);
            place_character(world, character, ((float3) { door.x + out.x, at.y, door.z + out.z }));
            zox_tst_cg_stage++;
            zox_tst_cg_frames = 0;
        }
        return zox_tst_cg_frames > 600;
    }
    if (zox_tst_cg_stage == 1) {
        zox_tst_waiting = "settled outside";
        if (++zox_tst_cg_frames > 60) {
            zox_tst_cg_stage++;
            zox_tst_cg_frames = 0;
        }
        return 0;
    }
    zox_tst_waiting = "goto door";
    return zox_tst_cg_walk(world, "door 6");
}

static byte zox_tst_control_goto_npc_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    // a villager six blocks off, on the test level's open ground
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    if (zox_tst_cg_stage == 0) {
        const entity realm = zox_get_link(world, character, RealmLink);
        const entity humanoid = zox_tst_realm_humanoid(world, realm);
        const float3 at = float3_add(zox_getv(character, Position3D), (float3) { 6 * zox_getv(local_terrain, BlockScale), 0, 0 });
        const entity npc = spawn_character3_npc(world, humanoid, realm, local_terrain, 1, 0, 0, at, quaternion_identity, NULL);
        zox_add(npc, Villager);
        zox_tst_cg_stage = 1;
        return 0;
    }
    if (zox_tst_cg_stage++ < 60) {
        zox_tst_waiting = "the villager spawned";
        return 0;
    }
    zox_tst_progress(zox_tst_cg_frames);
    zox_tst_waiting = "goto villager";
    // it walks off (a metre a second, its own way for two seconds): followed, not where it was
    const entity npc = control_go.target;
    if (zox_tst_cg_frames > 1 && zox_tst_cg_frames < 120 && zox_valid(npc)) {
        const float3 at = zox_getv(npc, Position3D);
        zox_setv(npc, Position3D, float3_add(at, (float3) { (float) zox_delta_time, 0, 0 }));
    }
    return zox_tst_cg_walk(world, "villager 24");
}

static void zox_tst_control_goto_check(ecs* world) {
    (void) world;
    zox_tst_check(!strncmp(zox_tst_cg_said, "goto: reached", 13), "goto didn't reach it: [%s]", zox_tst_cg_said);
}
