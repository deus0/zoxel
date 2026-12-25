// its view's outlines, drawn as its picture is: from the view's depth and mask, as a render texture's pass draws a
//  camera's (post_outlines_bind). Returns whether it bound them
static byte portal_outlines_bind(ecs* world, guint material, const MaterialPortal* attributes, entity view, float focal) {
    if (attributes->outline_plane[0] < 0) {
        return 0;   // a shader without them (gles2)
    }
    const byte bound = post_outlines_bind(material, zox_getv(view, RenderBufferLink), focal, zox_getv(view, ProjectionMatrix));
    if (zox_xr_active && zox_disable_post_processing) {
        zox_gpu_float4(attributes->outline_data, float4_zero);  // the eyes' world has none then either
    }
    return bound;
}

// a view drawing: where its picture has what
static void portal_picture_taken(ecs* world, entity view) {
    PortalPicture* picture = zox_getm(view, PortalPicture);
    const int2 size = zox_getv(view, PixelSize);
    const byte eyes = zox_has(view, CameraCarry);
    const float4 part = eyes ? camera_eye_viewport(size, render_eye) : (float4) { 0, 0, size.x, size.y };
    const float4x4 onto = float4x4_to_viewport(part, size);
    const float4x4 projection = float4x4_multiply(camera_clipped_projection(zox_getv(view, ProjectionMatrix),
        zox_getv(view, TransformMatrix), zox_getv(view, CameraClip)), onto);
    picture->eyes[eyes ? render_eye : 0] = (portal_eye_picture) {
        .matrix = float4x4_multiply(render_camera_matrix, onto),
        .depth_plane = float4x4_depth_plane(projection),
        .across = { (part.x + 0.5f) / size.x, (part.x + part.z - 0.5f) / size.x },
        .focal = projection.y.y * size.y * 0.5f,
    };
    picture->drawn = picture->texture != 0;
}

// the picture on a portal, by the eye it's drawn for: both of them in one pass (multiview), else the one
static void portal_picture_bind(const MaterialPortal* attributes, const PortalPicture* picture, float4x4 there) {
    for (byte i = 0; i < 2 && (!i || attributes->view_matrix[1] >= 0); i++) {
        const portal_eye_picture* eye = &picture->eyes[render_eye == render_eyes_both ? i : render_eye];
        zox_gpu_float4x4(attributes->view_matrix[i], float4x4_multiply(there, eye->matrix));
        zox_gpu_float2(attributes->across[i], eye->across);
        zox_gpu_float4(attributes->outline_plane[i], eye->depth_plane);
    }
    zox_gpu_bind_texture(picture->texture);
}

// draws portals: each shows the camera drawing now its own view past the other one, or without one (shut, too far, too
//  many portals deep, See Through Portals off) its colour. A headset's eyes have no camera of their own: the xr camera's views
void portal_render3_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const entity viewer = zox_valid(renderer_camera) ? renderer_camera : zox_xr_active ? main_cameras[0] : 0;
    if (zox_valid(viewer) && zox_has(viewer, PortalPicture)) {
        portal_picture_taken(world, viewer);
    }
    const entity portal_material = zox_get_link(world, prefab_portal, MaterialLink);
    const guint material = zox_valid(portal_material) ? zox_getv(portal_material, MaterialGPULink) : 0;
    if (!material) {
        zox_sys_on_end();
        return;
    }
    const MaterialPortal* attributes = zox_get(portal_material, MaterialPortal);
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(Size2);
    zox_sys_in(Color);
    zox_sys_in(MeshGPULink);
    zox_sys_in(MeshRenderCount);
    zox_sys_in(PortalOpened);
    camera_filtering_begin();
    byte begun = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(Size2, whole);
        zox_sys_i(Color, tint);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(MeshRenderCount, indicies);
        zox_sys_i(PortalOpened, opened);
        const float2 size = float2_multiply_float(whole->value, opened->value);
        if (opened->value <= 0 || !indicies->value || !mesh->value.x || !mesh->value.y) {
            continue;
        }
        camera_filtering_check();
        if (!begun) {
            begun = 1;
            zox_gpu_material(material);
            zox_gpu_layered_begin();
            zox_gpu_float(attributes->time, (float) fmod(zox_current_time, 2 * M_PI));
        }
        const entity other = zox_get_link(world, e, PortalLink);
        const entity view = !zox_valid(other) || !viewer ? 0 : portal_view_of(world, e, viewer);
        const PortalPicture* picture = view ? zox_get(view, PortalPicture) : NULL;
        const byte open = picture && picture->drawn && picture->texture && zox_getv(view, PortalSeen) == zox_current_time;
        const float4x4 model = float4x4_transform_scale3(position->value, rotation->value, (float3) { size.x, size.y, 1 });
        zox_gpu_float4x4(attributes->mvp_matrix, float4x4_multiply(model, render_camera_matrix));
        byte outlines = 0;
        if (open) {
            // a point on it comes out of the other mirrored across: its own model there (quad3_carry)
            const float4x4 there = float4x4_transform_scale3(zox_getv(other, Position3D), zox_getv(other, Rotation3D),
                (float3) { -size.x, size.y, -1 });
            outlines = portal_outlines_bind(world, material, attributes, view, picture->eyes[0].focal);
            portal_picture_bind(attributes, picture, there);
        }
        zox_gpu_float(attributes->open, open);
        zox_gpu_float4(attributes->size, (float4) { size.x, size.y, 0, 0 });
        zox_gpu_float4(attributes->tint, color_to_float4(tint->value));
        zox_gpu_bind_buffer_element(mesh->value.x);
        opengl_enable_vertex_buffer(attributes->vertex_position, mesh->value.y);
        zox_gpu_render3(indicies->value);
        if (outlines) {
            zox_gpu_bind_texture_unit(1, 0);
            zox_gpu_bind_texture_unit(2, 0);
        }
        if (open) {
            zox_gpu_reset_texture();
        }
    }
    if (begun) {
        zox_gpu_layered_end();
        zox_gpu_disable_attribute(attributes->vertex_position);
        zox_gpu_reset_mesh();
        zox_disable_material();
    }
    zox_sys_on_end();
} zoxd_system(portal_render3_system);
