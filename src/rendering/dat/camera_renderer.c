// stores camera data to use in camera pass systems
entity renderer_camera;
float4x4 render_camera_matrix;
float3 render_camera_position;
color_rgb renderer_fog_color;
byte renderer_layer = 0;
byte render_camera_fov;
float render_viewport_height = 1;    // the drawn view's height in pixels (points sized in the world: particles)

// fog
byte is_render_fog = 1;
float fog_density = 0.03f; // 0326f;
static const char fog_arg_name[] = "fog";
static const float2 fog_setting_bounds = { 0, 1 };
float fog_settings_mul = 0.048f;   // the Fog setting (0 to 1) to fog_density

static inline float get_fog_density() {
    return is_render_fog ?
        fog_density * fog_density :
        0;
}

// the camera drawing now is under water (cameras.Underwater, set in camera_render3_system): a thick blue fog
byte render_underwater = 0;
const color_rgb render_underwater_color = { 28, 72, 120 };
#define render_underwater_density 0.15f   // fully blue about 5m out, 9 blocks (fog is 1.1 - 2^(-density * z^2))

static inline float4 get_fog_value() {
    const color_rgb color = render_underwater ? render_underwater_color : renderer_fog_color;
    const float density = render_underwater ? render_underwater_density : get_fog_density();
    return float4_from_float3(color_rgb_to_float3(color), density);
}

// the face view, a dev tool (the Face View and Face Grid settings, doc/howto/playtest.md): every 3D mesh flat, each
//  face its direction's colour, a grid of render_face_grid metres on it (view.glsl zox_face_view)
byte render_face_view = 0;
byte mesh_fades = 1;        // the Fades setting (--fades, --nofades, sys/mesh_fade.c): off, a mesh shows or goes at once
float render_face_grid = 0.5f;  // a game block (a 16th of it a block's voxel)

// what every 3D shader knows of the camera drawing now: res/shaders/view.glsl's RenderView block (std140, float4s
//  and a float4x4 only so it lays out as in c), uploaded once a camera (render_view_upload), read by every draw
//  (doc/howto/shaders.md)
typedef struct {
    float4 fog_data;        // the fog's colour (xyz, darkened by the sky's light) and density (w)
    float4 sky_tint;        // the sky's light on the world (xyz): its suns summed, at least the night's
    float4 sun_direction;   // towards the brightest sun (xyz), normalized
    float4 sun_color;       // its colour (xyz): its realm's sunset low down
    float4 camera_position; // the camera's place (xyz): height fog
    float4 frag_viewport;   // a fragment's gl_FragCoord back to the viewport (zox_gpu_frag_viewport)
    float4x4 clip_to_view;  // clip space back to a point's offset from the camera, world axes (fog by direction)
    float4 face_view;       // the face view: on (x), its grid's unit (y), sky grain phase (z)
    float4 depth_from_w;    // clip z from clip w (float4x4_depth_from_w), 0 for the matrix's own
} RenderView;
#define zox_render_view_binding 1
guint render_view_ubo = 0;

// multiview (doc/plans/multiview.md, zox_gpu_multiview): view.glsl's RenderEyes, each view's part of the camera
//  - both eyes in one pass (render_eyes_both): render_camera_matrix the head's view, each eye's projection after it
//  - else (one eye, a render texture) identity projections, the camera's own fog for both
typedef struct {
    float4x4 projections[2];    // the head's view to the eye's clip space
    float4x4 clip_to_views[2];  // as RenderView's clip_to_view
    float4 positions[2];        // the eye's place
} RenderEyes;
#define zox_render_eyes_binding 2
guint render_eyes_ubo = 0;
RenderEyes render_eyes;         // set before render_view_upload while both eyes draw
#define render_eyes_both 2
byte render_eye = 0;            // the eye drawing: 0 the left, or a camera with one, 1 the right, or both in one pass
float4x4 render_cull_matrix;    // while both draw: a frustum holding them

// the frustum to cull by: the camera's, or one holding both eyes
static inline float4x4 render_view_cull() {
    return render_eye == render_eyes_both ? render_cull_matrix : render_camera_matrix;
}

// clip space back to a point's offset from position (world axes), view_projection's
static inline float4x4 render_clip_to_view(float3 position, float4x4 view_projection) {
    return float4x4_inverse(float4x4_multiply(float4x4_position(position), view_projection));
}

// made before any material request is processed, again after a gpu restore
void render_view_create() {
    render_view_ubo = zox_gpu_create_buffer();
    zox_gpu_ubo_initialize(render_view_ubo, zox_render_view_binding, sizeof(RenderView));
    if (zox_gpu_multiview) {
        render_eyes_ubo = zox_gpu_create_buffer();
        zox_gpu_ubo_initialize(render_eyes_ubo, zox_render_eyes_binding, sizeof(RenderEyes));
    }
    zox_gpu_ubo_reset();
}

void render_view_dispose() {
    if (render_view_ubo) {
        zox_gpu_dispose_buffer(render_view_ubo);
        render_view_ubo = 0;
    }
    if (render_eyes_ubo) {
        zox_gpu_dispose_buffer(render_eyes_ubo);
        render_eyes_ubo = 0;
    }
}

// the eyes' block: both eyes' (render_eyes_both), else this camera's alone in both
static inline void render_eyes_upload(float4x4 clip_to_view) {
    if (!render_eyes_ubo) {
        return;
    }
    if (render_eye != render_eyes_both) {
        for (byte i = 0; i < 2; i++) {
            render_eyes.projections[i] = float4x4_identity;
            render_eyes.clip_to_views[i] = clip_to_view;
            render_eyes.positions[i] = float4_from_float3(render_camera_position, 1);
        }
    }
    zox_gpu_ubo_set(render_eyes_ubo, sizeof(RenderEyes), &render_eyes);
}

// a camera starting to draw, its render_ values, viewport and target set: its view for every shader, its sky from
//  the camera, depth_from_w its projection's
void render_view_upload(ecs* world, entity camera, float4 depth_from_w, float2 viewport_position, float2 viewport_size) {
    if (!render_view_ubo) {
        return;
    }
    const float3 tint = zox_valid(camera) && zox_has(camera, SkyTint) ? zox_getv(camera, SkyTint) : float3_one;
    const float3 sun = zox_valid(camera) && zox_has(camera, SunDirection) ? zox_getv(camera, SunDirection) : float3_up;
    const float3 sun_color = zox_valid(camera) && zox_has(camera, SunColor) ? zox_getv(camera, SunColor) : float3_one;
    float4 fog = get_fog_value();
    fog.x *= tint.x;
    fog.y *= tint.y;
    fog.z *= tint.z;
    // the view projection with the camera at the origin, inverted: offsets stay small (mediump in the shaders)
    const float4x4 clip_to_view = render_clip_to_view(render_camera_position, render_camera_matrix);
    const RenderView view = {
        fog,
        float4_from_float3(tint, 1),
        float4_from_float3(sun, 0),
        float4_from_float3(sun_color, 1),
        float4_from_float3(render_camera_position, 1),
        zox_gpu_frag_viewport(viewport_position, viewport_size),
        clip_to_view,
        { render_face_view, render_face_grid, (float) fmod(zox_current_time * 0.37, 1.0), 0 },
        depth_from_w
    };
    zox_gpu_ubo_set(render_view_ubo, sizeof(RenderView), &view);
    render_eyes_upload(clip_to_view);
    zox_gpu_ubo_reset();
}

void set_camera_fog_color(ecs* world, color_rgb fog) {
    for (int i = 0; i < main_cameras_count; i++) {
        entity camera = main_cameras[i];
        if (zox_valid(camera)) {
            zox_setv(camera, FogColor, fog);
        } else {
            zox_logw("Main Camera Invalid at [%i]", i)
        }
    }
}