// shared by tests of a flat thing on a wall (portal_layered, ui3_layered): a red wall, the thing on it, a camera that moves
//  - at the middle of the world, 500 and 2000 metres out: a matrix's rounding grows with its place, and the two flickered
//    there, a few metres off (doc/modules/maths.md)
//  - a picture for each of the camera's places, none of the wall may show through the thing's middle
#define zox_tst_wall_places 3
#define zox_tst_wall_moves 8
#define zox_tst_wall_shots (zox_tst_wall_places * zox_tst_wall_moves)
#define zox_tst_wall_half 0.4f     // the thing's, metres
#define zox_tst_wall_settle 6      // camera passes from a change to its picture
typedef entity (*zox_tst_wall_spawn)(ecs*, const quad3*);  // the thing, half as big as the quad3 it's given
const float3 zox_tst_wall_at[zox_tst_wall_places] = { { 0.5f, 20.5f, 0.5f }, { 500.5f, 20.5f, 350.5f }, { 2000.5f, 20.5f, 1400.5f } };
entity zox_tst_wall_camera = 0, zox_tst_wall_cube = 0, zox_tst_wall_thing = 0;
float4x4 zox_tst_wall_matrices[zox_tst_wall_shots];
int zox_tst_wall_shot = 0;
uint zox_tst_wall_passes = 0;
byte zox_tst_wall_taken = 0;

static quad3 zox_tst_wall_quad(int place) {
    return (quad3) { zox_tst_wall_at[place], quaternion_from_normal_up((float3) { 0, 0, 1 }, (float3) { 0, 1, 0 }),
        { zox_tst_wall_half, zox_tst_wall_half } };
}

static const char* zox_tst_wall_name(const char* name, int shot) {
    static char path[64];
    snprintf(path, sizeof(path), "%s_%im_%i.bmp", name, (int) zox_tst_wall_at[shot / zox_tst_wall_moves].x, shot % zox_tst_wall_moves);
    return path;
}

// round it from 3 to 12 metres off, from either side
static void zox_tst_wall_look(ecs* world) {
    const int move = zox_tst_wall_shot % zox_tst_wall_moves;
    const float3 at = zox_tst_wall_at[zox_tst_wall_shot / zox_tst_wall_moves];
    const float away = 3 + move * 9.0f / (zox_tst_wall_moves - 1), turn = (move % 2 ? 0.7f : -0.5f) + move * 0.031f;
    const float3 eye = { at.x + sinf(turn) * away, at.y + 0.37f + move * 0.113f, at.z + cosf(turn) * away };
    const float4 rotation = camera_look_at(eye, at);
    if (!zox_valid(zox_tst_wall_camera)) {
        zox_tst_wall_camera = spawn_viewport_camera(world, main_app, eye, rotation, 60, viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_wall_camera, Color, ((color) { 20, 24, 32, 255 }));
    }
    zox_setv(zox_tst_wall_camera, Position3D, eye);
    zox_setv(zox_tst_wall_camera, Rotation3D, rotation);
    zox_tst_wall_passes = zox_tst_camera_render_passes;
}

// call it once the shaders it needs are there, until it returns 1
byte zox_tst_wall_ready(ecs* world, const char* name, zox_tst_wall_spawn spawn) {
    zox_tst_progress(zox_tst_wall_shot * 100000 + zox_tst_camera_render_passes);
    fog_density = 0;
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "a screenshot";
        return 0;
    }
    if (zox_tst_wall_taken) {
        zox_tst_wall_taken = 0;
        zox_tst_wall_shot++;
        if (zox_tst_wall_shot == zox_tst_wall_shots) {
            return 1;
        }
        if (zox_tst_wall_shot % zox_tst_wall_moves == 0) {
            zox_delete(zox_tst_wall_cube);
            zox_delete(zox_tst_wall_thing);
            zox_tst_wall_cube = zox_tst_wall_thing = 0;
        }
        zox_tst_wall_look(world);
    }
    if (!zox_tst_wall_cube) {
        quad3 q = zox_tst_wall_quad(zox_tst_wall_shot / zox_tst_wall_moves);
        zox_tst_wall_cube = spawn_cube(world, prefab_cube, quad3_world(&q, (float3) { 0, 0, -1 }), 2);
        zox_setv(zox_tst_wall_cube, Color, ((color) { 230, 30, 30, 255 }));
        zox_tst_wall_thing = spawn(world, &q);
        zox_tst_wall_look(world);
        return 0;
    }
    zox_tst_waiting = "the wall and what's on it to draw";
    if (!zox_getv(zox_tst_wall_cube, MeshGPULink).x || !zox_getv(zox_tst_wall_thing, MeshGPULink).x || !zox_getv(zox_tst_wall_thing, MeshRenderCount) ||
        (zox_has(zox_tst_wall_thing, TextureGPULink) && !zox_getv(zox_tst_wall_thing, TextureGPULink)))
    {
        zox_tst_wall_passes = zox_tst_camera_render_passes;
        return 0;
    }
    if (zox_tst_camera_render_passes - zox_tst_wall_passes < zox_tst_wall_settle) {
        return 0;
    }
    zox_tst_wall_matrices[zox_tst_wall_shot] = zox_getv(zox_tst_wall_camera, ViewProjectionMatrix);
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(zox_tst_wall_name(name, zox_tst_wall_shot)));
    zox_tst_wall_taken = 1;
    return 0;
}

void zox_tst_wall_check(const char* name) {
    zox_tst_check(zox_tst_wall_shot == zox_tst_wall_shots, "it stopped at picture [%i]", zox_tst_wall_shot);
    for (int i = 0; i < zox_tst_wall_shot; i++) {
        int2 size;
        byte* picture = zox_load_bmp(zox_tst_path(zox_tst_wall_name(name, i)), &size);
        const quad3 q = zox_tst_wall_quad(i / zox_tst_wall_moves);
        int points = 0, wall = 0;
        for (int j = 0; picture && j < 1600; j++) {
            // its middle: its corners may be round
            const float3 p = quad3_world(&q, (float3) { (j % 40 / 39.0f - 0.5f) * q.half.x, (j / 40 / 39.0f - 0.5f) * q.half.x, 0 });
            const float4 at = float4x4_multiply_float4(zox_tst_wall_matrices[i], (float4) { p.x, p.y, p.z, 1 });
            const int x = (int) ((at.x / at.w * 0.5f + 0.5f) * size.x), y = (int) ((0.5f - at.y / at.w * 0.5f) * size.y);
            if (at.w > 0 && x >= 0 && y >= 0 && x < size.x && y < size.y) {
                const byte* c = zox_tst_pixel(picture, size, x, y);
                points++;
                wall += c[0] > c[2] + 60;
            }
        }
        free(picture);
        zox_tst_check(points == 1600 && !wall, "[%s] [%i] of [%i] points are the wall", zox_tst_wall_name(name, i), wall, points);
    }
}
