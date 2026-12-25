// its view's outlines, drawn as its picture is: from the view's depth and mask, as a render texture's pass draws a
//  camera's (post_outlines_bind). Returns whether it bound them
static byte portal_outlines_bind(ecs* world, guint material, const MaterialPortal* attributes, entity view, const PortalPicture* picture) {
    if (attributes->outline_plane < 0) {
        return 0;   // a shader without them (gles2)
    }
    const float focal = picture->size.y / (2 * tanf(zox_getv(view, FieldOfView) * 0.5f * degreesToRadians));
    zox_gpu_float4(attributes->outline_plane, picture->depth_plane);
    return post_outlines_bind(material, zox_getv(view, RenderBufferLink), focal, zox_getv(view, ProjectionMatrix));
}

// draws portals: each shows the camera drawing now its own view past the other one, or without one (shut, too far, too
//  many portals deep, in xr, See Through Portals off) its colour
void portal_render3_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    PortalPicture* own = zox_valid(renderer_camera) && zox_has(renderer_camera, PortalPicture) ? zox_getm(renderer_camera, PortalPicture) : NULL;
    if (own) {
        own->matrix = render_camera_matrix;     // a view drawing: where its picture has what
        own->depth_plane = float4x4_depth_plane(camera_clipped_projection(zox_getv(renderer_camera, ProjectionMatrix),
            zox_getv(renderer_camera, TransformMatrix), zox_getv(renderer_camera, CameraClip)));
        own->drawn = own->texture != 0;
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
        const entity view = !zox_valid(other) ? 0 : portal_view_of(world, e, renderer_camera);
        const PortalPicture* picture = view ? zox_get(view, PortalPicture) : NULL;
        const byte open = picture && picture->drawn && picture->texture && zox_getv(view, PortalSeen) == zox_current_time;
        const float4x4 model = float4x4_transform_scale3(position->value, rotation->value, (float3) { size.x, size.y, 1 });
        zox_gpu_float4x4(attributes->mvp_matrix, float4x4_multiply(model, render_camera_matrix));
        byte outlines = 0;
        if (open) {
            // a point on it comes out of the other mirrored across: its own model there (quad3_carry)
            const float4x4 there = float4x4_transform_scale3(zox_getv(other, Position3D), zox_getv(other, Rotation3D),
                (float3) { -size.x, size.y, -1 });
            zox_gpu_float4x4(attributes->view_matrix, float4x4_multiply(there, picture->matrix));
            outlines = portal_outlines_bind(world, material, attributes, view, picture);
            zox_gpu_bind_texture(picture->texture);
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
