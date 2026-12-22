void tile_mesh2_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position2);
    zox_sys_in(Scale1);
    zox_sys_in(MeshGPULink);
    zox_sys_in(UvsGPULink);
    zox_sys_in(MeshRenderCount);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position2, position);
        zox_sys_i(Scale1, scale);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(UvsGPULink, uvs);
        zox_sys_i(MeshRenderCount, count);
        if (!count->value || !mesh->value.x || !mesh->value.y || !uvs->value) {
            continue;
        }
        const entity atlas = zox_get_link(world, e, MeshTextureLink);
        const entity material = zox_get_link(world, e, MaterialLink);
        const TextureGPULink* texture = atlas ? zox_get(atlas, TextureGPULink) : NULL;
        const MaterialGPULink* program = material ? zox_get(material, MaterialGPULink) : NULL;
        if (!texture || !texture->value || zox_has(atlas, TextureDirty) || !program || !program->value) {
            continue;
        }
        const int2 tiles = zox_getv(atlas, TilemapSize);
        const MaterialTextured2D attributes = create_MaterialTextured2D(program->value);
        const gint tile_size = zox_gpu_get_material_property(program->value, "tile_size");
        zox_gpu_material(program->value);
        zox_gpu_float4x4(attributes.camera_matrix, render_camera_matrix);
        zox_gpu_float3(attributes.position, (float3) { position->value.x, position->value.y, 0 });
        zox_gpu_float(attributes.scale, scale->value);
        zox_gpu_float2(tile_size, (float2) { 1.0f / tiles.x, 1.0f / tiles.y });
        zox_gpu_bind_texture(texture->value);
        zox_gpu_bind_buffer_element(mesh->value.x);
        zox_gpu_bind_buffer_array(mesh->value.y);
        zox_gpu_enable_attribute_float2(attributes.vertex_position);
        zox_gpu_bind_buffer_array(uvs->value);
        zox_gpu_enable_attribute_float2(attributes.vertex_uv);
        zox_gpu_render(count->value);
        zox_gpu_disable_attribute(attributes.vertex_uv);
        zox_gpu_disable_attribute(attributes.vertex_position);
        zox_gpu_reset_mesh();
        zox_gpu_reset_texture();
        zox_disable_material();
    }
    zox_sys_on_end();
} zoxd_system(tile_mesh2_render_system);
