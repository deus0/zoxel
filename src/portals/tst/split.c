// tst: portal_split, a mesh half through a portal shows on both sides, each half cut at its own portal
//  - a cube a metre a side, its middle 0.2 in front of the way in: 0.7 of it is still there, 0.3 has come out
//  - a camera on each portal's line, looking along its surface from the side: whole first, then split. The two halves it
//    draws add up to the whole, and none of either is behind its portal
//  - run: bash bsh/tst.sh portal_split --module portals (--vulkan): in the whole game the menu fades over its pictures
#define zox_tst_psplit_front 0.2f
const char* zox_tst_psplit_shots[] = { "portal_split_whole.bmp", "portal_split_in.bmp", "portal_split_out.bmp" };
int zox_tst_psplit_stage = 0;
uint zox_tst_psplit_passes = 0;
entity zox_tst_psplit_camera = 0;
entity zox_tst_psplit_body = 0, zox_tst_psplit_mesh = 0;

static quad3 zox_tst_psplit_quad(byte out) {
    return out ? zox_tst_pv_quad((float3) { 60, 1010, 20 }, (float3) { 0.6f, 0.8f, 0 }) : zox_tst_pv_quad((float3) { 0, 1000, 0 }, (float3) { 0, 0, 1 });
}

// from the side: in front of the portal is right on the screen
static void zox_tst_psplit_look(ecs* world, byte out) {
    const quad3 q = zox_tst_psplit_quad(out);
    // looks along its x (-z of the camera), its up the camera's, its front the camera's right
    const float4 side = quaternion_from_axis_angle((float3) { 0, 1, 0 }, -90 * degrees_to_radians);
    zox_setv(zox_tst_psplit_camera, Position3D, quad3_world(&q, (float3) { -3, 0, 0 }));
    zox_setv(zox_tst_psplit_camera, Rotation3D, quaternion_rotate(q.rotation, side));
}

static entity zox_tst_psplit_cube(ecs* world, entity parent, float3 position) {
    const entity e = zox_ins(world, prefab_lit_mesh);
    zox_set_parent(world, e, parent);
    MeshIndicies indicies = { 0 };
    MeshVertices vertices = { 0 };
    MeshColors colors = { 0 };
    initialize_MeshIndicies(&indicies, 36);
    initialize_MeshVertices(&vertices, 24);
    initialize_MeshColors(&colors, 24);
    for (int f = 0; f < 6; f++) {
        const int axis = f / 2, u = (axis + 1) % 3, v = (axis + 2) % 3;
        for (int c = 0; c < 4; c++) {
            float p[3];
            p[axis] = f % 2 ? 0.5f : -0.5f;
            p[u] = (c == 1 || c == 2) == (f % 2) ? 0.5f : -0.5f;
            p[v] = c >= 2 ? 0.5f : -0.5f;
            vertices.value[f * 4 + c] = (float3) { p[0], p[1], p[2] };
            colors.value[f * 4 + c] = (color) { 230, 40, 200, 0 };
        }
        const int quad[] = { 0, 1, 2, 0, 2, 3 };
        for (int k = 0; k < 6; k++) {
            indicies.value[f * 6 + k] = f * 4 + quad[k];
        }
    }
    zox_set_ptr(e, MeshIndicies, indicies);
    zox_set_ptr(e, MeshVertices, vertices);
    zox_set_ptr(e, MeshColors, colors);
    zox_add(e, DisableParentTransform);
    zox_setv(e, Position3D, position);
    zox_setv(e, TransformMatrix, float4x4_position(position));
    zox_add(e, MeshDirty);
    return e;
}

byte zox_tst_portal_split_ready(ecs* world) {
    zox_tst_progress(zox_tst_camera_render_passes);
    if (zox_screenshot_request[0]) {
        zox_tst_waiting = "a screenshot";
        return 0;
    }
    if (!zox_tst_psplit_stage) {
        zox_tst_waiting = "the app and its shaders";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(material_colored3D) || !zox_getv(material_colored3D, MaterialGPULink)) {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
        zox_tst_psplit_camera = spawn_viewport_camera(world, main_app, float3_zero, quaternion_identity, 60, viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_psplit_camera, Color, ((color) { 20, 24, 32, 255 }));
        zox_tst_psplit_look(world, 0);
        const quad3 in = zox_tst_psplit_quad(0);
        zox_tst_psplit_body = zox_new();
        zox_tst_psplit_mesh = zox_tst_psplit_cube(world, zox_tst_psplit_body, quad3_world(&in, (float3) { 0, 0, zox_tst_psplit_front }));
        zox_tst_psplit_passes = zox_tst_camera_render_passes;
        zox_tst_psplit_stage = 1;
        return 0;
    }
    zox_tst_waiting = "the cube to draw";
    if (zox_tst_camera_render_passes - zox_tst_psplit_passes < zox_tst_pv_settle || !zox_getv(zox_tst_psplit_mesh, MeshRenderCount)) {
        return 0;
    }
    if (zox_tst_psplit_stage <= 3) {
        // whole, then split, then split from the other side: what's asked for now is drawn by the next
        const byte shot = zox_tst_psplit_stage - 1;
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(zox_tst_psplit_shots[shot]));
        zox_tst_psplit_stage += 10;
        return 0;
    }
    zox_tst_psplit_stage -= 9;
    if (zox_tst_psplit_stage == 4) {
        zox_tst_check(zox_has(zox_tst_psplit_mesh, MeshSplit), "the body's mesh isn't split");
        mesh_split_set(world, zox_tst_psplit_body, NULL);
        return 1;
    }
    const quad3 in = zox_tst_psplit_quad(0), out = zox_tst_psplit_quad(1);
    const MeshSplit split = portal_body_split(&in, &out);
    zox_add(zox_tst_psplit_mesh, Invisible);    // hidden with its chunk: split, it shows
    mesh_split_set(world, zox_tst_psplit_body, &split);
    zox_tst_psplit_look(world, zox_tst_psplit_stage == 3);
    zox_tst_psplit_passes = zox_tst_camera_render_passes;
    return 0;
}

void zox_tst_portal_split_check(ecs* world) {
    (void) world;
    int front[3] = { 0 }, behind[3] = { 0 };
    for (int i = 0; i < 3; i++) {
        int2 size;
        byte* shot = zox_load_bmp(zox_tst_path(zox_tst_psplit_shots[i]), &size);
        zox_tst_check(shot != NULL, "[%s] is missing", zox_tst_psplit_shots[i]);
        for (int y = 0; shot && y < size.y; y++) {
            for (int x = 0; x < size.x; x++) {
                const byte* c = zox_tst_pixel(shot, size, x, y);
                if (c[0] > c[1] + 60 && c[2] > c[1] + 60) {
                    // the plane is the screen's middle column (a pixel or two for the bit left behind it)
                    *(x >= size.x / 2 - 3 ? &front[i] : &behind[i]) += 1;
                }
            }
        }
        free(shot);
        zox_log("[tst] [%s] [%i] points in front of the portal, [%i] behind", zox_tst_psplit_shots[i], front[i], behind[i]);
    }
    const int whole = front[0] + behind[0];
    zox_tst_check(whole > 2000 && behind[0] > whole / 5, "the whole cube isn't on both sides of the line, [%i] and [%i]", front[0], behind[0]);
    zox_tst_check(front[1] > whole / 2 && front[2] > whole / 6, "a half is missing, [%i] in and [%i] out of [%i]", front[1], front[2], whole);
    zox_tst_check(!behind[1] && !behind[2], "a half shows behind its portal, [%i] in and [%i] out", behind[1], behind[2]);
    zox_tst_check(abs(front[1] + front[2] - whole) < whole / 12, "the halves [%i] and [%i] don't make the whole [%i]", front[1], front[2], whole);
}
