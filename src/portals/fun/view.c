// A body's view goes through with it
//  - first person: its eye is the point that goes through, so nothing it sees jumps. It looks the same way out, its body
//    stood up under it: the turn is split between the body's heading and the look's pitch, a roll is dropped
//  - third person: the camera swings round with the body's heading
#define portal_view_pitch_most (89 * degrees_to_radians)

// a camera's place in the frame of the body carrying it
typedef struct {
    entity camera;      // 0 for none
    float3 offset;
    float4 rotation;
} portal_eye;

// the camera a body sees through its own eyes by, from the bones it rides (their local transforms: the world ones are
//  still last frame's)
//  - a headset's: only where it is. Where it looks is the player's (xr/fun/body.c turns the view), and it's never moved off
//    a portal its head went back behind: it goes back through
static portal_eye portal_body_eye(ecs* world, entity body) {
    portal_eye eye = { 0, float3_zero, quaternion_identity };
    const entity camera = zox_get_link(world, body, CameraLink);
    if (!zox_valid(camera) || !zox_has(camera, LocalPosition3D) || !zox_has(camera, LocalRotation3D) ||
        zox_getv(camera, CameraState) != zox_camera_state_first_person) {
        return eye;
    }
    entity e = camera;
    for (byte i = 0; i < 16 && zox_valid(e) && e != body; i++, e = zox_get_parent(world, e)) {
        if (!zox_has(e, LocalPosition3D)) {
            return eye;
        }
        const float4 rotation = zox_has(e, LocalRotation3D) ? zox_getv(e, LocalRotation3D) : quaternion_identity;
        const float scale = e != camera && zox_has(e, LocalScale1) ? zox_getv(e, LocalScale1) : 1;
        eye.offset = float3_add(zox_getv(e, LocalPosition3D), float4_rotate_float3(rotation, float3_scale(eye.offset, scale)));
        eye.rotation = quaternion_rotate(rotation, eye.rotation);
    }
    if (e != body) {
        return (portal_eye) { 0, float3_zero, quaternion_identity };
    }
    if (zox_has(body, Scale1)) {
        eye.offset = float3_scale(eye.offset, zox_getv(body, Scale1));
    }
    eye.camera = zox_has(camera, XrCamera) ? 0 : camera;
    return eye;
}

// the point of a body that goes through: its eye, else its middle
static inline float3 portal_body_point(const portal_eye* eye, float3 position, float4 rotation) {
    return float3_add(position, float4_rotate_float3(rotation, eye->offset));
}

// how far up a rotation looks, its -z
static inline float portal_look_pitch(float4 rotation, float3 up) {
    return asinf(clampf(float3_dot(float4_rotate_float3(rotation, (float3) { 0, 0, -1 }), up), -1, 1));
}

// a body's rotation out the other side, its view's look with it: one that stands (Balanced) is stood up on `up`
static float4 portal_body_turn(ecs* world, entity body, const portal_eye* eye, float4 turn, float4 rotation, float3 up) {
    const float4 turned = float4_normalize(quaternion_rotate(turn, rotation));
    if (!zox_has(body, Balanced)) {
        return turned;
    }
    if (!eye->camera) {
        return quaternion_stand(turned, up, (float3) { 0, 0, 1 });
    }
    const float4 look = quaternion_rotate(turned, eye->rotation);
    const float4 stood = quaternion_stand(look, up, (float3) { 0, 0, -1 });
    const float pitch = clampf(portal_look_pitch(look, up), -portal_view_pitch_most, portal_view_pitch_most);
    const float more = pitch - portal_look_pitch(quaternion_rotate(stood, eye->rotation), up);
    LocalRotation3D* local = zox_getm(eye->camera, LocalRotation3D);
    local->value = float4_normalize(quaternion_rotate(local->value, quaternion_from_axis_angle((float3) { 1, 0, 0 }, more)));
    return stood;
}

// its meshes on both sides while it's in one: cut a little behind each portal, no gap between the halves
static inline MeshSplit portal_body_split(const quad3* in, const quad3* out) {
    MeshSplit split = { quad3_carry_matrix(in, out), quad3_plane(in), quad3_plane(out) };
    split.here.w += portal_surface_offset;
    split.there.w += portal_surface_offset;
    return split;
}

// a camera orbiting a body (not carried by it) round to the same side of it
static void portal_orbit_turn(ecs* world, entity body, float3 from, float4 rotation_from, float3 to, float4 rotation_to) {
    const entity camera = zox_get_link(world, body, CameraLink);
    if (!zox_valid(camera) || !zox_has(camera, Euler) || zox_getv(camera, CameraState) != zox_camera_state_third_person) {
        return;
    }
    const float3 a = float4_rotate_float3(rotation_from, (float3) { 0, 0, 1 }), b = float4_rotate_float3(rotation_to, (float3) { 0, 0, 1 });
    const float yaw = atan2f(b.x, b.z) - atan2f(a.x, a.z);
    const float4 turn = quaternion_from_axis_angle((float3) { 0, 1, 0 }, yaw);
    zox_getm(camera, Euler)->value.y += yaw;
    Position3D* position = zox_getm(camera, Position3D);
    position->value = float3_add(to, float4_rotate_float3(turn, float3_sub(position->value, from)));
    Rotation3D* rotation = zox_getm(camera, Rotation3D);
    rotation->value = float4_normalize(quaternion_rotate(turn, rotation->value));
}
