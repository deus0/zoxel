// Camera and viewport tests
//  - camera_viewports: viewport rects from screen_to_canvas, grids of them tile the window exactly
//  - camera_projection: the perspective matrix puts the fov's edges on the viewport's edges
//  - camera_look_at: camera_look_at turns a camera so its target lands in the middle of its view, y up
//  - camera_viewport_spawn: spawn_viewport_camera in a 2x2 grid, sized, projected, resized with
//      the window, a screen texture each (doc/plans/hdr.md A5), forgotten by the app and their textures gone once deleted
//  - camera_downscale: viewport_downscale on a bare app, render cameras a quarter, screen cameras whole, resized
//  - camera_orthographic: the orthographic projection, a unit high view, no perspective
//  - camera_frustum (src/streaming/tst/frustum.c): which boxes a camera sees, the chunk culling check
//  - camera_filter (src/geometry/tst/filter.c): CameraFilter / CameraRenderer, who draws what
//  - run: bash bsh/tst.sh camera_viewports (pure logic ones are quick, on the main menu)
//  - the visual one: tst model_views (src/controllers/tst/model_views.c)

#define zox_tst_camera_epsilon 0.001f

byte zox_tst_camera_ready_now(ecs* world) {
    (void) world;
    return 1;
}

// the view projection of a camera at position with rotation, the same maths as the camera systems
//  - far: its CameraFarDistance
float4x4 zox_tst_camera_view_projection(
    float3 position,
    float4 rotation,
    float aspect,
    float fov,
    float far_distance)
{
    float4x4 projection;
    calculate_perspective_projection_matrix(&projection, aspect, camera_near_distance, far_distance, fov);
    const float4x4 view = float4x4_inverse(float4x4_transform(position, rotation));
    return float4x4_multiply(view, projection);
}

// tst: camera_viewports
void zox_tst_camera_viewports_check(ecs* world) {
    (void) world;
    const int2 full_hd = { 1920, 1080 };
    // the whole screen
    int2 size = screen_to_canvas_size(full_hd, single_screen_to_canvas);
    int2 position = screen_to_canvas_position(full_hd, single_screen_to_canvas);
    zox_tst_check(int2_equals(size, full_hd), "single viewport size [%ix%i]", size.x, size.y);
    zox_tst_check(int2_equals(position, int2_zero), "single viewport position [%ix%i]", position.x, position.y);
    // a 2x2 grid: 0 top left, 1 top right, 2 bottom left, 3 bottom right (gl's y goes up)
    const int2 expected_positions[4] = { { 0, 540 }, { 960, 540 }, { 0, 0 }, { 960, 0 } };
    for (int i = 0; i < 4; i++) {
        const float4 cell = viewport_grid_cell(i, 2, 2);
        size = screen_to_canvas_size(full_hd, cell);
        position = screen_to_canvas_position(full_hd, cell);
        zox_tst_check(int2_equals(size, (int2) { 960, 540 }), "grid cell [%i] size [%ix%i]", i, size.x, size.y);
        zox_tst_check(int2_equals(position, expected_positions[i]), "grid cell [%i] at [%ix%i], expected [%ix%i]",
            i, position.x, position.y, expected_positions[i].x, expected_positions[i].y);
    }
    // grids tile odd sizes exactly: every pixel covered once
    const int2 odd_sizes[3] = { { 1001, 777 }, { 33, 17 }, { 1366, 768 } };
    const int2 grids[4] = { { 2, 2 }, { 3, 1 }, { 1, 3 }, { 3, 3 } };
    for (int s = 0; s < 3; s++) {
        const int2 screen = odd_sizes[s];
        for (int g = 0; g < 4; g++) {
            const int columns = grids[g].x;
            const int rows = grids[g].y;
            byte* covered = calloc((size_t) screen.x * screen.y, 1);
            int overlaps = 0;
            int outside = 0;
            for (int i = 0; i < columns * rows; i++) {
                const float4 cell = viewport_grid_cell(i, columns, rows);
                const int2 cell_size = screen_to_canvas_size(screen, cell);
                const int2 cell_position = screen_to_canvas_position(screen, cell);
                for (int x = cell_position.x; x < cell_position.x + cell_size.x; x++) {
                    for (int y = cell_position.y; y < cell_position.y + cell_size.y; y++) {
                        if (x < 0 || y < 0 || x >= screen.x || y >= screen.y) {
                            outside++;
                            continue;
                        }
                        if (covered[x + y * screen.x]++) {
                            overlaps++;
                        }
                    }
                }
            }
            int missed = 0;
            for (int p = 0; p < screen.x * screen.y; p++) {
                missed += !covered[p];
            }
            free(covered);
            zox_tst_check(!missed && !overlaps && !outside,
                "[%ix%i] grid on [%ix%i]: [%i] pixels missed, [%i] overlapped, [%i] outside",
                columns, rows, screen.x, screen.y, missed, overlaps, outside);
        }
    }
    // a bad grid falls back to the whole screen
    const float4 bad = viewport_grid_cell(0, 0, 2);
    zox_tst_check(float4_equals(bad, single_screen_to_canvas), "a 0 column grid isn't the whole screen");
}

// tst: camera_projection
void zox_tst_camera_projection_check(ecs* world) {
    (void) world;
    const float fovs[3] = { 45, 60, 90 };
    const float aspects[3] = { 1, 16 / 9.0f, 0.5f };
    float worst = 0;
    for (int f = 0; f < 3; f++) {
        for (int a = 0; a < 3; a++) {
            const float fov = fovs[f];
            const float aspect = aspects[a];
            float4x4 projection;
            calculate_perspective_projection_matrix(&projection, aspect, camera_near_distance, camera_far_distance, fov);
            // fov is vertical: a point on the fov's top edge, any distance, is at the viewport's top
            const float distance = 10;
            const float half_height = distance * tanf(fov * 0.5f * degreesToRadians);
            const float half_width = half_height * aspect;
            const float4 top = camera_project_point(projection, (float3) { 0, half_height, -distance });
            const float4 corner = camera_project_point(projection, (float3) { half_width, -half_height, -distance });
            const float4 centre = camera_project_point(projection, (float3) { 0, 0, -distance });
            const float4 behind = camera_project_point(projection, (float3) { 0, 0, distance });
            const float error = fabsf(top.y - 1) + fabsf(top.x) +
                fabsf(corner.x - 1) + fabsf(corner.y + 1) +
                fabsf(centre.x) + fabsf(centre.y);
            if (error > worst) {
                worst = error;
            }
            zox_tst_check(top.w > 0 && centre.z > -1 && centre.z < 1, "fov [%.0f] aspect [%.2f]: a point in front isn't in the depth range (w [%f] z [%f])",
                fov, aspect, top.w, centre.z);
            zox_tst_check(behind.w < 0, "fov [%.0f] aspect [%.2f]: a point behind the camera has w [%f]", fov, aspect, behind.w);
        }
    }
    zox_tst_check(worst < zox_tst_camera_epsilon, "fov edges off the viewport edges by [%f]", worst);
}

// tst: camera_look_at
void zox_tst_camera_look_at_check(ecs* world) {
    (void) world;
    // the identity looks down -z
    const float4 forward = camera_look_at(float3_zero, (float3) { 0, 0, -5 });
    zox_tst_check(float4_length(float4_subtract(forward, quaternion_identity)) < zox_tst_camera_epsilon,
        "looking down -z isn't the identity [%f %f %f %f]", forward.x, forward.y, forward.z, forward.w);
    // a camera looking at a target sees it in the middle, and what's above it higher up
    uint seed = 4321;
    float worst_centre = 0;
    int below = 0;
    int behind = 0;
    int not_unit = 0;
    const int samples = 500;
    for (int i = 0; i < samples; i++) {
        float values[6];
        for (int v = 0; v < 6; v++) {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            values[v] = (float) (seed % 20001) / 1000.0f - 10.0f;  // -10 to 10
        }
        float3 position = { values[0], values[1], values[2] };
        float3 target = { values[3], values[4], values[5] };
        // the four model_views angles, and straight down (yaw has no meaning there)
        if (i < 5) {
            const float3 views[5] = { { 0, 1, 6 }, { 6, 1, 0 }, { 0, 1, -6 }, { 4, 4, 4 }, { 0, 8, 0 } };
            target = float3_zero;
            position = views[i];
        }
        if (float3_length(float3_subtract(target, position)) < 0.5f) {
            continue;
        }
        const float4 rotation = camera_look_at(position, target);
        if (fabsf(float4_length(rotation) - 1) > zox_tst_camera_epsilon) {
            not_unit++;
        }
        const float4x4 view_projection = zox_tst_camera_view_projection(position, rotation, 16 / 9.0f, 60, camera_far_distance);
        const float4 seen = camera_project_point(view_projection, target);
        if (seen.w <= 0) {
            behind++;
            continue;
        }
        const float error = fabsf(seen.x) + fabsf(seen.y);
        if (error > worst_centre) {
            worst_centre = error;
        }
        // up stays up (when not looking near straight up or down)
        const float3 direction = float3_normalize(float3_subtract(target, position));
        if (fabsf(direction.y) < 0.9f) {
            const float3 above = float3_add(target, (float3) { 0, 0.1f, 0 });
            const float4 seen_above = camera_project_point(view_projection, above);
            if (seen_above.y <= seen.y) {
                below++;
            }
        }
    }
    zox_tst_check(!not_unit, "[%i] look rotations aren't unit length", not_unit);
    zox_tst_check(!behind, "[%i] targets are behind the camera looking at them", behind);
    zox_tst_check(worst_centre < zox_tst_camera_epsilon, "a target is off the view's centre by [%f]", worst_centre);
    zox_tst_check(!below, "[%i] points above the target are seen below it (upside down)", below);
}

// tst: camera_orthographic, the orthographic projection: a unit high view, as wide as its aspect
void zox_tst_camera_orthographic_check(ecs* world) {
    (void) world;
    const int2 sizes[3] = { { 1920, 1080 }, { 600, 600 }, { 300, 900 } };
    for (int i = 0; i < 3; i++) {
        const int2 size = sizes[i];
        const float aspect = size.x / (float) size.y;
        const float4x4 projection = calculate_orthographic_matrix(size);
        const float4 corner = camera_project_point(projection, (float3) { 0.5f * aspect, 0.5f, 0 });
        const float4 other = camera_project_point(projection, (float3) { -0.5f * aspect, -0.5f, 0 });
        const float4 near_point = camera_project_point(projection, (float3) { 0, 0, 0.9f });
        const float4 far_point = camera_project_point(projection, (float3) { 0, 0, -0.9f });
        // no perspective: distance doesn't shrink things
        const float4 deep = camera_project_point(projection, (float3) { 0.25f, 0.25f, -0.9f });
        const float4 shallow = camera_project_point(projection, (float3) { 0.25f, 0.25f, 0.9f });
        zox_tst_check(fabsf(corner.x - 1) + fabsf(corner.y - 1) < zox_tst_camera_epsilon,
            "[%ix%i] the view's top right lands at [%f %f]", size.x, size.y, corner.x, corner.y);
        zox_tst_check(fabsf(other.x + 1) + fabsf(other.y + 1) < zox_tst_camera_epsilon,
            "[%ix%i] the view's bottom left lands at [%f %f]", size.x, size.y, other.x, other.y);
        zox_tst_check(near_point.z > -1 && near_point.z < 1 && far_point.z > -1 && far_point.z < 1 && near_point.z < far_point.z,
            "[%ix%i] depths out of order or range: near [%f] far [%f]", size.x, size.y, near_point.z, far_point.z);
        zox_tst_check(fabsf(deep.x - shallow.x) + fabsf(deep.y - shallow.y) < zox_tst_camera_epsilon,
            "[%ix%i] orthographic shrinks with distance", size.x, size.y);
    }
}

// checks a camera sits in a cell of the window (scaled down when it draws to a texture)
void zox_tst_camera_in_cell(ecs* world, entity camera, int2 window, float4 cell, const char* label) {
    if (!zox_valid(camera)) {
        zox_tst_check(0, "%s: camera missing", label);
        return;
    }
    const int2 full = screen_to_canvas_size(window, cell);
    const int2 expected_size = camera_viewport_size(world, camera, full);
    const int2 expected_position = screen_to_canvas_position(window, cell);
    const int2 size = zox_getv(camera, PixelSize);
    const int2 position = zox_getv(camera, ScreenPosition);
    zox_tst_check(int2_equals(size, expected_size), "%s [%s]: size [%ix%i], expected [%ix%i]",
        label, zox_getn(camera), size.x, size.y, expected_size.x, expected_size.y);
    zox_tst_check(int2_equals(position, expected_position), "%s [%s]: at [%ix%i], expected [%ix%i]",
        label, zox_getn(camera), position.x, position.y, expected_position.x, expected_position.y);
}

#include "mode.c"
#include "xr.c"
#include "downscale.c"

void zox_tsts_cameras() {
    zox_tst_add("camera_mode_switch", zox_tst_camera_ready_now, zox_tst_camera_mode_switch_check, 30);
    zox_tst_set_setup("camera_mode_switch", NULL, 1);
    zox_tst_add("camera_viewports", zox_tst_camera_ready_now, zox_tst_camera_viewports_check, 30);
    zox_tst_set_setup("camera_viewports", NULL, 1);
    zox_tst_add("camera_projection", zox_tst_camera_ready_now, zox_tst_camera_projection_check, 30);
    zox_tst_set_setup("camera_projection", NULL, 1);
    zox_tst_add("camera_look_at", zox_tst_camera_ready_now, zox_tst_camera_look_at_check, 30);
    zox_tst_set_setup("camera_look_at", NULL, 1);
    zox_tst_add("camera_orthographic", zox_tst_camera_ready_now, zox_tst_camera_orthographic_check, 30);
    zox_tst_set_setup("camera_orthographic", NULL, 1);
    zox_tst_add("camera_projection_angles", zox_tst_camera_ready_now, zox_tst_camera_projection_angles_check, 30);
    zox_tst_set_setup("camera_projection_angles", NULL, 1);
    zox_tst_add("camera_free_roam", zox_tst_camera_ready_now, zox_tst_camera_free_roam_check, 30);
    zox_tst_set_setup("camera_free_roam", NULL, 1);
    zox_tst_add("camera_xr_eyes", zox_tst_camera_ready_now, zox_tst_camera_xr_eyes_check, 30);
    zox_tst_set_setup("camera_xr_eyes", NULL, 1);
    zox_tst_add("camera_downscale", zox_tst_camera_ready_now, zox_tst_camera_downscale_check, 30);
    zox_tst_set_setup("camera_downscale", NULL, 1);
}
