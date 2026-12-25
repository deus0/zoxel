/*
What's seen through portals

A camera near an open portal in its view has a view of its own past the other one (PortalView, PortalViewer): a camera
placed as the first is to the first portal, so what it draws is what's seen through it. It has the same lens, and is
clipped at the way out (CameraClip): the wall the way out is on isn't in its way. It draws first (CameraEarly) into its
texture, which the portal shows (sys/render.c).

A view has views of its own, of the portals seen through its portal: a view of a view, portal_view_depth deep, the last
shows them as their colour. The deepest draws first (CameraEarlyOrder), so none is read before it's drawn. All a camera's
are within its portal_views_most: the portals it sees itself first, then the ones in the nearest of those.

A headset's camera (XrCamera) is one viewer with two eyes: a portal's open to both or to neither, so they never disagree. A
view of its has a picture for each eye, side by side in one texture. Here it's only placed where the head was, for what's
loaded and culled: the eyes are where the head is as they draw, and so are their pictures (CameraCarry, xr/fun/eye_early.c).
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

static entity spawn_portal_view(ecs* world, entity portal, entity viewer, entity terrain, int2 size, float fov, const float4* angles, byte depth) {
    const entity e = spawn_camera(world, prefab_portal_view, float3_zero, quaternion_identity, 0, fov, int2_zero, size, float4_zero);
    zox_link(world, e, PortalView, portal);
    zox_link(world, e, PortalViewer, viewer);
    zox_setv(e, CameraEarlyOrder, depth);
    if (angles) {
        zox_setv(e, FieldOfViewAngles, *angles);
        zox_setv(e, CameraCarry, float4x4_identity);
    }
    const entity realm = zox_valid(terrain) ? zox_get_link(world, terrain, RealmLink) : 0;
    if (zox_valid(realm)) {
        zox_link(world, e, RealmLink, realm);   // its sky's light (camera_sky_system)
    }
    return e;
}

// a camera, or a view of one, looking for portals
typedef struct {
    entity camera;
    float3 position;
    float4 rotation;
    const quad3* window;    // the way out a view looks through, NULL for the camera itself
    byte depth;             // portals it's through already
    byte draws;             // it's drawn this frame
    float4x4 carry;         // from the camera to here
} portal_look;

// a camera's views: what's the same for all of them
typedef struct {
    const portal_door* doors;
    int count, left;        // left: views it may still have
    byte spawns;            // makes the missing ones, else places those there are
    int2 size;
    float fov, nearest, farthest;
    float4x4 projection;
    const float4* angles;   // a headset's: its eyes' views in one (FieldOfViewAngles), NULL for a camera with one
    FogColor fog;
    const color* sky;       // its Color, NULL without one
} portal_views;

// the open portals it sees through, its nearest first: in view, in its window, seen from their front. How many of `most`
static int portal_views_pick(const portal_views* v, const portal_look* look, int* picked, int most) {
    plane planes[6], window[6];
    planes_from_view_projection(float4x4_multiply(float4x4_inverse(float4x4_transform(look->position, look->rotation)), v->projection), planes);
    if (look->window) {
        quad3_window_planes(look->window, look->position, window);
    }
    const float reach = v->angles ? portal_eyes_reach : 0;     // what either eye might see
    float distances[most + 1];
    int count = 0;
    for (int d = 0; most && d < v->count; d++) {
        const quad3* q = &v->doors[d].in;
        const float distance = quad3_distance(q, look->position), radius = hypotf(q->half.x, q->half.y) + reach;
        if (distance >= portal_view_distance || quad3_local(q, look->position).z <= -reach || !is_sphere_in_frustum(planes, q->position, radius) ||
            (look->window && !is_sphere_in_frustum(window, q->position, radius))) {
            continue;
        }
        int at = count;
        while (at > 0 && distances[at - 1] > distance) {
            at--;
        }
        if (at >= most) {
            continue;
        }
        count = int_min(count + 1, most);
        for (int k = count - 1; k > at; k--) {
            distances[k] = distances[k - 1];
            picked[k] = picked[k - 1];
        }
        distances[at] = distance;
        picked[at] = d;
    }
    return count;
}

static int2 portal_view_size(const portal_views* v) {
    const float scale = clampf(portal_view_scale, portal_view_scale_least, 1);
    const int2 size = { int_max(1, v->size.x * scale), int_max(1, v->size.y * scale) };
    return v->angles ? camera_eyes_size(size) : size;
}

// a view placed past its portal, 1 if it's drawn this frame
static byte portal_view_place(ecs* world, const portal_views* v, const portal_door* door, const portal_look* look, byte viewer_draws) {
    const entity view = look->camera;
    zox_setm(view, PortalSeen, zox_current_time);
    PortalPicture* picture = zox_getm(view, PortalPicture);
    // one in another as often as the one it's in
    const byte draws = look->depth > 1 ? viewer_draws : !picture->drawn || ++picture->age >= portal_view_rate;
    zox_set_tag(view, CameraIdle, !draws);
    if (!draws) {
        return 0;   // where its picture was drawn from
    }
    picture->age = 0;
    if (!zox_has(view, Streamer)) {
        zox_add(view, Streamer);    // chunks only it sees are drawn too (chunk_frustum_system)
    }
    float4 clip = quad3_plane(&door->out);
    clip.w += portal_view_clip;
    zox_setm(view, Position3D, look->position);
    zox_setm(view, Rotation3D, look->rotation);
    zox_setm(view, CameraClip, clip);
    zox_setm(view, PixelSize, portal_view_size(v));
    zox_setm(view, FieldOfView, v->fov);
    if (v->angles) {
        zox_setm(view, FieldOfViewAngles, *v->angles);
        zox_setm(view, CameraCarry, look->carry);
    }
    zox_setm(view, CameraNearDistance, v->nearest);
    zox_setm(view, CameraFarDistance, v->farthest);
    zox_setm(view, FogColor, v->fog.value);
    if (v->sky) {
        zox_setv(view, Color, *v->sky);
    }
    return 1;
}

// the views of a camera, or of a view of it, then theirs
static void portal_views_walk(ecs* world, portal_views* v, const portal_look* look) {
    const int most = int_min(v->left, v->count);
    int picked[most + 1];
    const int count = portal_views_pick(v, look, picked, most);
    v->left -= count;
    for (int i = 0; i < count; i++) {
        const portal_door* door = &v->doors[picked[i]];
        const entity view = portal_view_of(world, door->e, look->camera);
        if (!view) {
            if (v->spawns) {
                spawn_portal_view(world, door->e, look->camera, door->terrain, portal_view_size(v), v->fov, v->angles, look->depth);
            }
            continue;   // its own once it's there
        }
        portal_look next = { view, quad3_carry(&door->in, &door->out, look->position),
            float4_normalize(quaternion_rotate(quad3_turn(&door->in, &door->out), look->rotation)), &door->out, look->depth + 1, 0,
            float4x4_multiply(look->carry, quad3_carry_matrix(&door->in, &door->out)) };
        next.draws = v->spawns || portal_view_place(world, v, door, &next, look->draws);
        if (next.depth < portal_view_depth) {
            portal_views_walk(world, v, &next);
        }
    }
}

// every camera's views: the ones it doesn't have yet made, or the ones it has placed
static void portal_views_cameras(iter* it, byte spawns) {
    zox_sys_query();
    zox_sys_world();
    const int portals = portal_see_through && portal_view_distance > 0 && portal_views_most ? portal_doors_count(world, query) : 0;
    portal_door doors[portals + 1];
    const int count = portals ? portal_doors_get(world, query, doors, portals) : 0;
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
        portal_views views = { doors, count, portal_views_most, spawns, size->value, fov->value, nearest->value, farthest->value,
            projection->value, zox_has(e, XrCamera) ? &zox_get(e, FieldOfViewAngles)->value : NULL, *fog, zox_has(e, Color) ? &zox_get(e, Color)->value : NULL };
        const portal_look look = { e, position->value, rotation->value, NULL, 0, 1, float4x4_identity };
        portal_views_walk(world, &views, &look);
    }
}

// the views cameras don't have yet, placed from the next frame on (portal_views_system)
void portal_views_spawn_system(iter* it) {
    zox_sys_on_begin();
    portal_views_cameras(it, 1);
    zox_sys_on_end();
} zoxd_system(portal_views_spawn_system);

// each camera's views placed past its portals, as it is before them
void portal_views_system(iter* it) {
    zox_sys_on_begin();
    portal_views_cameras(it, 0);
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
