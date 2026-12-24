/*
What's seen through portals

A camera near an open portal in its view has a view of its own past the other one (PortalView, PortalViewer): a camera
placed as the first is to the first portal, so what it draws is what's seen through it. It has the same lens, and is
clipped at the way out (CameraClip): the wall the way out is on isn't in its way. It draws first (CameraEarly) into its
texture, which the portal shows (sys/render.c).

Not in a view: it shows portals as their colour, so there's no end of them nor a texture drawn while it's read.
*/

// a portal's view for a camera, 0 without one
static entity portal_view_of(ecs* world, entity portal, entity viewer) {
    entity found = 0;
    zox_each_linked(world, PortalView, portal, view) {
        if (zox_get_link(world, view, PortalViewer) == viewer) {
            found = view;
        }
    }
    return found;
}

static entity spawn_portal_view(ecs* world, entity portal, entity viewer, entity terrain, int2 size, float fov) {
    const entity e = spawn_camera(world, prefab_portal_view, float3_zero, quaternion_identity, 0, fov, int2_zero, size, float4_zero);
    zox_link(world, e, PortalView, portal);
    zox_link(world, e, PortalViewer, viewer);
    const entity realm = zox_valid(terrain) ? zox_get_link(world, terrain, RealmLink) : 0;
    if (zox_valid(realm)) {
        zox_link(world, e, RealmLink, realm);   // its sky's light (camera_sky_system)
    }
    return e;
}

// how far the open portals a camera has views of are from it, FLT_MAX for the others: its nearest, in view, seen from
//  their front
static void portal_views_pick(const portal_door* doors, int count, float3 position, float4 rotation, float4x4 projection, float* distances) {
    plane planes[6];
    planes_from_view_projection(float4x4_multiply(float4x4_inverse(float4x4_transform(position, rotation)), projection), planes);
    float all[count];
    for (int d = 0; d < count; d++) {
        const quad3* q = &doors[d].in;
        const float distance = quad3_distance(q, position);
        all[d] = distance < portal_view_distance && quad3_local(q, position).z > 0 &&
            is_sphere_in_frustum(planes, q->position, hypotf(q->half.x, q->half.y)) ? distance : FLT_MAX;
    }
    for (int d = 0; d < count; d++) {
        int nearer = 0;
        for (int o = 0; o < count; o++) {
            nearer += all[o] < all[d] || (all[o] == all[d] && o < d);
        }
        distances[d] = nearer < portal_views_most ? all[d] : FLT_MAX;
    }
}

static int2 portal_view_size(int2 size) {
    const float scale = clampf(portal_view_scale, portal_view_scale_least, 1);
    return (int2) { int_max(1, size.x * scale), int_max(1, size.y * scale) };
}

// the views cameras don't have yet, moved from the next frame on (portal_views_system)
void portal_views_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    const int portals = portal_view_distance > 0 && portal_views_most ? portal_doors_count(world, query) : 0;
    portal_door doors[portals + 1];
    const int count = portals ? portal_doors_get(world, query, doors, portals) : 0;
    float distances[portals + 1];
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(PixelSize);
    zox_sys_in(FieldOfView);
    zox_sys_in(ProjectionMatrix);
    for (int i = 0; count && i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(PixelSize, size);
        zox_sys_i(FieldOfView, fov);
        zox_sys_i(ProjectionMatrix, projection);
        if (size->value.x <= 0 || size->value.y <= 0) {
            continue;
        }
        portal_views_pick(doors, count, position->value, rotation->value, projection->value, distances);
        for (int d = 0; d < count; d++) {
            if (distances[d] < FLT_MAX && !portal_view_of(world, doors[d].e, e)) {
                spawn_portal_view(world, doors[d].e, e, doors[d].terrain, portal_view_size(size->value), fov->value);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_views_spawn_system);

// each camera's views placed past its portals, as it is before them
void portal_views_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    const int portals = portal_view_distance > 0 && portal_views_most ? portal_doors_count(world, query) : 0;
    portal_door doors[portals + 1];
    const int count = portals ? portal_doors_get(world, query, doors, portals) : 0;
    float distances[portals + 1];
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(PixelSize);
    zox_sys_in(FieldOfView);
    zox_sys_in(CameraNearDistance);
    zox_sys_in(CameraFarDistance);
    zox_sys_in(ProjectionMatrix);
    zox_sys_in(FogColor);
    for (int i = 0; count && i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(PixelSize, size);
        zox_sys_i(FieldOfView, fov);
        zox_sys_i(CameraNearDistance, nearest);
        zox_sys_i(CameraFarDistance, farthest);
        zox_sys_i(ProjectionMatrix, projection);
        zox_sys_i(FogColor, fog);
        if (size->value.x <= 0 || size->value.y <= 0) {
            continue;
        }
        portal_views_pick(doors, count, position->value, rotation->value, projection->value, distances);
        for (int d = 0; d < count; d++) {
            const entity view = distances[d] < FLT_MAX ? portal_view_of(world, doors[d].e, e) : 0;
            if (!view) {
                continue;
            }
            zox_setm(view, PortalSeen, zox_current_time);
            PortalPicture* picture = zox_getm(view, PortalPicture);
            const byte redraw = !picture->drawn || ++picture->age >= portal_view_rate;
            zox_set_tag(view, CameraIdle, !redraw);
            if (!redraw) {
                continue;   // where its picture was drawn from
            }
            picture->age = 0;
            if (!zox_has(view, Streamer)) {
                zox_add(view, Streamer);    // chunks only it sees are drawn too (chunk_frustum_system)
            }
            const quad3* in = &doors[d].in;
            const quad3* out = &doors[d].out;
            float4 clip = quad3_plane(out);
            clip.w += portal_view_clip;
            zox_setm(view, Position3D, quad3_carry(in, out, position->value));
            zox_setm(view, Rotation3D, float4_normalize(quaternion_rotate(quad3_turn(in, out), rotation->value)));
            zox_setm(view, CameraClip, clip);
            zox_setm(view, PixelSize, portal_view_size(size->value));
            zox_setm(view, FieldOfView, fov->value);
            zox_setm(view, CameraNearDistance, nearest->value);
            zox_setm(view, CameraFarDistance, farthest->value);
            zox_setm(view, FogColor, fog->value);
            if (zox_has(e, Color)) {
                zox_setv(view, Color, zox_getv(e, Color));
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_views_system);

// views no camera wants now: not drawn, and after a while gone with their textures
void portal_views_idle_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PortalSeen);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PortalSeen, seen);
        if (seen->value == zox_current_time) {
            continue;
        }
        if (seen->value <= 0) {
            zox_setm(e, PortalSeen, zox_current_time);  // just made
            continue;
        }
        if (!zox_has(e, CameraIdle)) {
            zox_add(e, CameraIdle);
        }
        if (zox_has(e, Streamer)) {
            zox_remove(e, Streamer);
        }
        if (zox_current_time - seen->value > portal_view_keep) {
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_views_idle_system);

// a view's texture as big as it draws, its frame buffer drawing to it: when it's new, its screen's size or format changed,
//  or the gpu was lost
void portal_picture_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(PixelSize);
    zox_sys_in(TextureGPULink);
    zox_sys_in(FrameBufferLink);
    zox_sys_in(RenderBufferLink);
    zox_sys_out(PortalPicture);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(PixelSize, size);
        zox_sys_i(TextureGPULink, texture);
        zox_sys_i(FrameBufferLink, fbo);
        zox_sys_i(RenderBufferLink, rbo);
        zox_sys_o(PortalPicture, picture);
        const byte hdr = zox_camera_hdr() + zox_camera_bloom() * 2;
        if (!texture->value || !fbo->value || !rbo->value) {
            picture->drawn = 0;
            picture->texture = 0;
            continue;
        }
        if (int2_equals(picture->size, size->value) && picture->texture == texture->value && picture->fbo == fbo->value && picture->hdr == hdr) {
            continue;
        }
        render_camera_set_texture(fbo->value, rbo->value, texture->value, size->value, 0);
        picture->size = size->value;
        picture->texture = texture->value;
        picture->fbo = fbo->value;
        picture->hdr = hdr;
        picture->drawn = 0;
    }
    zox_sys_on_end();
} zoxd_system(portal_picture_system);
