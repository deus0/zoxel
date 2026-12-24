// a bone's matrix as bone.vert takes it (bone_rows): its first 3 rows (columns x y z w), its pivot folded into their w
static inline void bone_rows(float4x4 m, float3 pivot, float4* rows) {
    const float* c = &m.x.x;
    for (int r = 0; r < 3; r++) {
        rows[r] = (float4) { c[r], c[4 + r], c[8 + r], c[12 + r] - c[r] * pivot.x - c[4 + r] * pivot.y - c[8 + r] * pivot.z };
    }
}

// a skinned body's see through material: its owner's (a ghost's kind's MaterialLink, a TransparentMaterial), else 0
static inline entity skeleton3_see_through(ecs* world, entity owner) {
    const entity material = zox_valid(owner) ? zox_get_link(world, owner, MaterialLink) : 0;
    return zox_valid(material) && zox_has(material, TransparentMaterial) ? material : 0;
}

// draws skinned bodies: solid ones, or see through ones (a ghost's: blended at its material's Alpha, after the solid
//  things, testing depth without writing it, their back faces culled so a view inside one sees out)
static void skeleton3_render(iter* it, byte see_through) {
    zox_sys_world();
    entity rmaterial = transparent_meshes || see_through ? material_bonet : material_bone;
    if (!zox_valid(rmaterial)) {
#ifndef zox_headless
        zox_loge("(skeleton3_render_system) Bone Material Invalid");
#endif
        return;
    }
    byte has_set_material = 0;
    guint material_link = zox_getv(rmaterial, MaterialGPULink);
    const MaterialBone* material_attributes = zox_get(rmaterial, MaterialBone);
    zox_sys_begin();
    zox_sys_in(MeshGPULink);
    zox_sys_in(ColorsGPULink);
    zox_sys_in(BoneIndexGPULink);
    zox_sys_in(TransformMatrix);
    camera_filtering_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(ColorsGPULink, colors);
        zox_sys_i(BoneIndexGPULink, bone_indicies);
        zox_sys_i(TransformMatrix, matrix);
        // Both paths draw only uploaded indices; disposal clears this while the CPU arrays retain their old data.
        const byte gpu = zox_has(e, GpuMesh);
        const int count = zox_getv(e, MeshRenderCount);
        if (!count) {
            continue;
        }
        // NOTE: Skeleton meshes use their parent characters bones
        entity skeleton = zox_get_parent(world, e);
        if (!zox_valid(skeleton) || !zox_has(skeleton, BoneLinks)) {
            continue;
        }
        const BoneLinks* bones = zox_get(skeleton, BoneLinks);
        const entity owner = zox_get_parent(world, skeleton);
        const entity glass = skeleton3_see_through(world, owner);
        if (!bones->length || !glass != !see_through) {
            continue;
        }
//#ifdef zox_safety_checks
        if (!mesh->value.x ||
            !mesh->value.y ||
            !colors->value ||
            !bone_indicies->value)
        {
            // zox_loge("Skeleton Mesh invalid GPU Links [%s]", zox_getn(e));
            continue;
        }
//#endif
        camera_filtering_check();
        if (!has_set_material) {
            has_set_material = 1;
            if (see_through) {
                zox_gpu_enable_blend();
                zox_gpu_set_depth_mask(0);
            } else if (transparent_meshes) {
                zox_gpu_enable_blend();
                zox_gpu_disable_culling();
            }
            zox_gpu_material(material_link);
            // zox_gpu_float4x4(material_attributes->camera_matrix, render_camera_matrix);
            zox_gpu_float(material_attributes->paint_weights, paint_weights);
            if (!transparent_meshes && !see_through) {  // bonet.frag writes no mask
                outline_mask_begin(material_attributes->outline);
            }
        }
        if (material_attributes->alpha >= 0) {
            zox_gpu_float(material_attributes->alpha, glass && zox_has(glass, Alpha) ? zox_getv(glass, Alpha) : bonet_debug_alpha);
        }
        zox_gpu_float(material_attributes->fade, zox_valid(owner) ? mesh_fade_of(world, owner) : 0);
        // its character's light (characters3/sys/light.c), 1 without one
        zox_gpu_float(material_attributes->brightness, zox_valid(owner) && zox_has(owner, Brightness) ? zox_getv(owner, Brightness) : 1);
        zox_gpu_float(material_attributes->block_brightness, zox_valid(owner) && zox_has(owner, BlockBrightness) ? zox_getv(owner, BlockBrightness) : 0);
        // get local bone matrix, local to transform
        // Cache bone data to send to GPU
        float4x4 inverse = float4x4_inverse(matrix->value);
        float4 rows[bones->length * 3];
        for (int j = 0; j < bones->length; j++) {
            entity bone = bones->value[j];
#ifdef zox_safety_checks
            if (!zox_valid(bone)) {
                zox_loge("Bone at [%i] is invalid on Skeleton [%s]", j, zox_get_name(e));
                continue;
            }
#endif
            // Idk whats going on here
            if (!zox_has(bone, TransformMatrix)) {
                // zox_loge("Bone at [%s] has no TransformMatrix on Skeleton [%s]", zox_getn(bone), zox_getn(e));
                continue;
            }
            bone_rows(float4x4_multiply(zox_getv(bone, TransformMatrix), inverse), zox_getv(bone, BonePosition), &rows[j * 3]);
        }
        zox_gpu_float4_array(material_attributes->bone_rows, rows, bones->length * 3);
        zox_gpu_array_buffer_byte4(material_attributes->bone_index, bone_indicies->value);
        zox_gpu_bind_buffer_element(mesh->value.x);
        if (gpu) {
            // the compute shader's: vec4 vertices, rgba8 colours
            zox_gpu_array_buffer_float3_stride(material_attributes->vertex_position, mesh->value.y, sizeof(float4));
            zox_gpu_array_buffer_byte4(material_attributes->vertex_color, colors->value);
        } else {
            opengl_enable_vertex_buffer(material_attributes->vertex_position, mesh->value.y);
            opengl_enable_color_buffer(material_attributes->vertex_color, colors->value);
        }
        // zox_gpu_float4x4(material_attributes->transform_matrix, matrix->value);
        const MeshSplit* split = zox_has(e, MeshSplit) ? zox_get(e, MeshSplit) : NULL;
        for (byte half = 0; half < mesh_split_count(split); half++) {
            const float4x4 model = mesh_split_begin(split, half, matrix->value, material_attributes->split_plane);
            zox_gpu_float4x4(material_attributes->mvp_matrix, float4x4_multiply(model, render_camera_matrix));
            zox_gpu_render3(count);
            zox_drawn_skeleton_meshes++;
        }
        mesh_split_end(split, material_attributes->split_plane);
    }
    if (has_set_material) {
        zox_gpu_disable_attribute(material_attributes->vertex_color);
        zox_gpu_disable_attribute(material_attributes->vertex_position);
        zox_gpu_reset_mesh();
        outline_mask_end();
        zox_disable_material();
        if (see_through) {
            zox_gpu_set_depth_mask(1);
            zox_gpu_disable_blend();
        } else if (transparent_meshes) {
            zox_gpu_disable_blend();
            zox_gpu_enable_culling();
        }
    }
}

void skeleton3_render_system(iter* it) {
    zox_sys_on_begin();
    skeleton3_render(it, 0);
    zox_sys_on_end();
} zoxd_system(skeleton3_render_system);

void skeleton3_transparent_render_system(iter* it) {
    zox_sys_on_begin();
    skeleton3_render(it, 1);
    zox_sys_on_end();
} zoxd_system(skeleton3_transparent_render_system);
