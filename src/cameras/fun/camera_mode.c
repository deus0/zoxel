void set_main_cameras(int new_count) {
    main_cameras_count = new_count;
}

CameraSpawnData get_camera_preset(byte mode) {
    CameraSpawnData data = { 0 };
    if (mode == zox_camera_state_topdown) {
        data = camera_preset_top_down;
    } else if (mode == zox_camera_state_ortho) {
        data = camera_preset_ortho;
    } else if (mode == zox_camera_state_first_person) {
        data = camera_preset_first_person;
    } else if (mode == zox_camera_state_third_person) {
        data = camera_preset_third_person;
    } else if (mode == zox_camera_state_2D) {
        data = camera_preset_2D;
    }
    return data;
}

// the point an orbit camera looks at, over its target
static inline float3 orbit_look_point(float3 target) {
    return float3_add(target, (float3) { 0, orbit_height, 0 });
}

// where an orbit camera is: from its look point along its back (+z turned by yaw, raised by pitch, radians)
static inline float3 orbit_position(float3 look, float3 euler, float distance) {
    const float3 back = { sinf(euler.y) * cosf(euler.x), sinf(euler.x), cosf(euler.y) * cosf(euler.x) };
    return float3_add(look, float3_scale(back, distance));
}

// an orbit camera starts behind its target, looking its way, close in: it eases out from there (orbit.c)
static void set_camera_orbit(ecs* world, entity camera, entity target, float3 target_position, const CameraSpawnData* data) {
    const float4 rotation = zox_valid(target) && zox_has(target, Rotation3D) ? zox_getv(target, Rotation3D) : quaternion_identity;
    const float3 forward = float4_rotate_float3(rotation, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 });
    const float3 euler = { -data->euler.x * degreesToRadians, atan2f(-forward.x, -forward.z), 0 };
    const float3 look = orbit_look_point(target_position);
    const float3 position = orbit_position(look, euler, float3_length(data->position));
    zox_setv(camera, Euler, euler);
    zox_setv(camera, Position3D, position);
    zox_setv(camera, Rotation3D, camera_look_at(position, look));
}

// our main camera transformer
void set_camera_transform(ecs *world, entity camera, entity character, byte mode) {

    if (!zox_valid(camera)) {
        zox_loge("[set_camera_transform]: Invalid Camera");
        return;
    }

    float3 target_position = (float3) { 8, 0, 8 };
    if (zox_valid(character) && zox_has(character, Position3D)) {
        // zox_loge("[set_camera_transform]: Invalid Character");
        // return;
        float3 position = zox_getv(character, Position3D);
        target_position = position;
    }

    CameraSpawnData data = get_camera_preset(mode);

    if (data.follow_mode == zox_camera_follow_mode_attach) {
        zox_set(camera, LocalPosition3D, { data.position });
        zox_set(camera, Euler, { data.euler });
        zox_set(camera, LocalRotation3D, { quaternion_from_euler(float3_scale(data.euler, degreesToRadians)) });
    } else if (data.follow_mode == zox_camera_follow_mode_orbit) {
        set_camera_orbit(world, camera, character, target_position, &data);
    } else {
        zox_set(camera, Position3D, { float3_add(target_position, data.position) });
        zox_set(camera, Rotation3D, { quaternion_from_euler(float3_scale(data.euler, degreesToRadians)) });
    }
}

byte get_camera_state_fov(byte mode) {
    return get_camera_preset(mode).fov;
}

// a camera put in a mode on its target (0 for none yet): attached to it, following it or orbiting it
void set_camera_mode(ecs *world, entity e, entity target, byte mode) {
    // remove 2 camera modes for now
    if (mode == zox_camera_state_free) {
        mode = zox_camera_state_first_person;
    }
    const byte old_mode = zox_has(e, CameraState) ? zox_getv(e, CameraState) : zox_camera_state_idle;
    const byte old_follow_mode = get_camera_preset(old_mode).follow_mode;
    const byte follow_mode = get_camera_preset(mode).follow_mode;
    zox_set(e, CameraState, { mode });
    zox_set(e, FieldOfView, { get_camera_state_fov(mode) });
    zox_set_link(world, e, CameraTarget, target);   // in every mode: attached, its parent's the head bone
    if (old_follow_mode != follow_mode) {
        if (old_follow_mode == zox_camera_follow_mode_attach) {
            zox_set_parent(world, e, 0);
        } else if (old_follow_mode != zox_camera_follow_mode_orbit) {
            zox_set_link(world, e, CameraFollowLink, 0);
        }
        if (follow_mode == zox_camera_follow_mode_attach) {
            zox_set_parent(world, e, target);
        } else if (follow_mode == zox_camera_follow_mode_follow_xz) {
            zox_set_link(world, e, CameraFollowLink, target);
        } else if (follow_mode == zox_camera_follow_mode_orbit) {
            zox_setv(e, OrbitDistance, orbit_distance);
            zox_setv(e, OrbitIdle, 0);
        }
    }
    set_camera_transform(world, e, target, mode);
}
