// tsts for local coop (--splitscreen, a second player joined at boot), the screens: tst split_screen, the huds:
//  tst split_screen_huds, the land round two streamers: tst coop_streamers
int zox_tst_coop_frames = 0;

// tst: coop_saves, each player saves to its own file: player.dat, player2.dat
//  - they all saved and loaded player.dat, a continued coop game put every player at the last one saved
//  - waits until both files hold their character's position (it saves when it moves, character_save_system)
//  - run: bash bsh/tst.sh coop_saves
float zox_tst_coop_save_distances[2];

byte zox_tst_coop_saves_ready(ecs* world) {
    if (!zox_tst_coop_playing(world) || !zox_valid(local_realm)) {
        return 0;
    }
    zox_tst_waiting = "both players' saves to hold their positions";
    const FolderPath* path = zox_get(local_realm, FolderPath);
    byte saved = 0;
    for (int i = 0; i < 2; i++) {
        char name[32];
        SaveDataCharacter save;
        const entity character = zox_get_link(world, zox_players[i], CharacterLink);
        zox_tst_coop_save_distances[i] = 99999;
        if (zox_valid(character) && load_file_struct(path->value, get_player_save_file(zox_players[i], name, sizeof(name)),
            &save, sizeof(SaveDataCharacter))) {
            zox_tst_coop_save_distances[i] = float3_distance(save.position, zox_getv(character, Position3D));
            saved += zox_tst_coop_save_distances[i] < 0.1f;
        }
    }
    return saved == 2;
}

void zox_tst_coop_saves_check(ecs* world) {
    char name[32];
    zox_tst_check(!strcmp(get_player_save_file(zox_players[0], name, sizeof(name)), "player.dat"),
        "the first player saves to [%s]", name);
    zox_tst_check(!strcmp(get_player_save_file(zox_players[1], name, sizeof(name)), "player2.dat"),
        "the second player saves to [%s]", name);
    for (int i = 0; i < 2; i++) {
        zox_tst_check(zox_tst_coop_save_distances[i] < 0.1f, "player [%i]'s save is [%.2f] from its character",
            i + 1, zox_tst_coop_save_distances[i]);
    }
    const entity a = zox_get_link(world, zox_players[0], CharacterLink);
    const entity b = zox_get_link(world, zox_players[1], CharacterLink);
    if (zox_valid(a) && zox_valid(b)) {
        const float apart = float3_distance(zox_getv(a, Position3D), zox_getv(b, Position3D));
        zox_log("[tst] the players are [%.1f] apart", apart);
        zox_tst_check(apart > 0.5f, "the players are [%.2f] apart, the test can't tell their saves apart", apart);
    }
}

// tst: coop_billboards, split screen: a 3D ui faces each camera that draws it, not only the closest one
//  - billboard_system turns it to the closest camera; each camera's draw turns it on to face itself (element3_draw)
//  - the test level, a canvas between the players (waited on till its frame's matrix holds still), the second camera
//    turned a quarter round
//  - for each camera, the matrix it draws the canvas's frame with: facing as the camera does, at the same place, level
//      (the camera's roll left out, a VR head's tilt tilted them)
//  - run: bash bsh/tst.sh coop_billboards
entity zox_tst_coop_billboard = 0;
entity zox_tst_coop_billboard_frame = 0;

byte zox_tst_coop_billboards_ready(ecs* world) {
    if (!zox_tst_coop_playing(world) || main_cameras_count < 2) {
        return 0;
    }
    if (!zox_tst_coop_billboard) {
        const float3 a = zox_getv(main_cameras[0], Position3D);
        const float3 b = zox_getv(main_cameras[1], Position3D);
        const float3 at = float3_add(float3_scale(float3_add(a, b), 0.5f), (float3) { 0, 1, 0 });
        zox_tst_coop_billboard = spawn_canvas3(world, prefab_canvas3, at, 2, int2_single(64));
        zox_tst_coop_billboard_frame = spawn_element3(world, prefab_frame3, zox_tst_coop_billboard, float2_centre,
            int2_zero, int2_single(64));
        zox_tst_coop_frames = 0;
    }
    // its frame's matrix built (placed off the origin) and held 3 frames (turned to the closest camera), a 120 cap
    zox_tst_waiting = "the billboard to turn";
    static float4x4 last;
    static int still = 0;
    const float4x4 built = zox_getv(zox_tst_coop_billboard_frame, TransformMatrix);
    const byte placed = built.w.x || built.w.y || built.w.z;
    still = placed && !memcmp(&built, &last, sizeof(float4x4)) ? still + 1 : 0;
    last = built;
    return still >= 3 || ++zox_tst_coop_frames >= 120;
}

void zox_tst_coop_billboards_check(ecs* world) {
    const entity canvas = zox_tst_coop_billboard, frame = zox_tst_coop_billboard_frame;
    zox_tst_check(zox_valid(canvas) && zox_valid(frame), "no billboard");
    if (!zox_valid(canvas) || !zox_valid(frame)) {
        return;
    }
    // the second camera looks another way (the players turned apart), until the next frame turns it back
    //  and tilts its head (a VR head's roll), the billboard stays level
    zox_setv(main_cameras[1], Rotation3D, quaternion_rotate(quaternion_from_axis_angle((float3) { 0, 1, 0 },
        degrees_to_radians * 90), quaternion_from_axis_angle((float3) { 0, 0, 1 }, degrees_to_radians * 30)));
    const entity was = renderer_camera;
    const float4x4 built = zox_getv(frame, TransformMatrix);
    for (int i = 0; i < 2; i++) {
        renderer_camera = main_cameras[i];
        float4x4 turn;
        const float4x4 model = element3_billboard_turn(world, canvas, &turn) ? float4x4_multiply(built, turn) : built;
        const float4x4 facing = float4x4_rotation(quaternion_without_roll(zox_getv(main_cameras[i], Rotation3D)));
        const float3 forward = float3_normalize((float3) { model.z.x, model.z.y, model.z.z });
        const float3 expected = float3_normalize((float3) { facing.z.x, facing.z.y, facing.z.z });
        const float moved = float3_distance((float3) { model.w.x, model.w.y, model.w.z }, (float3) { built.w.x, built.w.y, built.w.z });
        zox_log("[tst] camera [%i] draws it facing [%.2fx%.2fx%.2f], it faces [%.2fx%.2fx%.2f], moved [%.3f]", i + 1,
            forward.x, forward.y, forward.z, expected.x, expected.y, expected.z, moved);
        zox_tst_check(float3_distance(forward, expected) < 0.01f, "camera [%i] draws the billboard facing another way", i + 1);
        zox_tst_check(moved < 0.01f, "camera [%i] draws the billboard [%.3f] from where it is", i + 1, moved);
        const float3 right = float3_normalize((float3) { model.x.x, model.x.y, model.x.z });
        zox_tst_check(fabsf(right.y) < 0.01f, "camera [%i] draws the billboard tilted, its right [%.2f] off level",
            i + 1, right.y);
    }
    renderer_camera = was;
}

#include "coop_crack.c"
#include "coop_pause.c"

void zox_tsts_coop(ecs* world) {
    (void) world;
    zox_tst_add("coop_block_crack", zox_tst_coop_block_crack_ready, zox_tst_coop_block_crack_check, 120);
    zox_tst_set_game("coop_block_crack");
    zox_tst_set_setup("coop_block_crack", zox_tst_coop_level_setup, 0);
    zox_tst_add("coop_pause", zox_tst_coop_pause_ready, zox_tst_coop_pause_check, 120);
    zox_tst_set_setup("coop_pause", zox_tst_coop_level_setup, 0);
    zox_tst_set_game("coop_pause");
    zox_tst_add("coop_billboards", zox_tst_coop_billboards_ready, zox_tst_coop_billboards_check, 120);
    zox_tst_set_setup("coop_billboards", zox_tst_coop_level_setup, 0);
    zox_tst_add("coop_saves", zox_tst_coop_saves_ready, zox_tst_coop_saves_check, 120);
    zox_tst_set_setup("coop_saves", zox_tst_coop_level_setup, 0);
}
