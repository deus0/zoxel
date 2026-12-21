// A draw: gl's state turned into a pipeline (found, or made and kept by its program), vertex buffers, uniforms
// (copied into the frame's ring) and textures (a descriptor set, reused while they match), then the draw

#define vk_topology_triangles 0
#define vk_topology_lines 1
#define vk_topology_points 2

// every pipeline made through one cache: the driver keeps what it compiled (a program a cube, the same shaders, its
//  pipeline made again from scratch took 100ms to 1s on the Quest: tst/vr/perf_walk.txt's hitches)
//  - kept in a file between runs (zox_gpu_cache_file, once the saves module sets it): read in once it's known, written
//    a few seconds after new pipelines (an app on a headset is killed, not closed) and as the device goes
VkPipelineCache vk_pipeline_cache = VK_NULL_HANDLE;
byte vk_pipeline_cache_read = 0;
byte vk_pipeline_cache_dirty = 0;
double vk_pipeline_cache_made = 0;
#define vk_pipeline_cache_save_after 5000   // ms after its last new pipeline

VkPipelineCache vulkan_pipeline_cache() {
    if (!vk_pipeline_cache) {
        const VkPipelineCacheCreateInfo info = { .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
        vulkan_check(vkCreatePipelineCache(vk_device, &info, NULL, &vk_pipeline_cache), "vkCreatePipelineCache");
    }
    return vk_pipeline_cache;
}

// the file's pipelines merged into the cache (a driver refuses another device's or version's: its header checked)
static void vulkan_pipeline_cache_load() {
    vk_pipeline_cache_read = 1;
    FILE* file = fopen(zox_gpu_cache_file, "rb");
    if (!file) {
        return;
    }
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    void* data = size > 0 ? malloc(size) : NULL;
    const byte read = data && fread(data, 1, size, file) == (size_t) size;
    fclose(file);
    if (read) {
        const VkPipelineCacheCreateInfo info = { .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
            .initialDataSize = size, .pInitialData = data };
        VkPipelineCache loaded = VK_NULL_HANDLE;
        if (vkCreatePipelineCache(vk_device, &info, NULL, &loaded) == VK_SUCCESS) {
            const VkPipelineCache into = vulkan_pipeline_cache();
            vkMergePipelineCaches(vk_device, into, 1, &loaded);
            vkDestroyPipelineCache(vk_device, loaded, NULL);
            zox_logv("+ vulkan pipelines read [%li] bytes [%s]", size, zox_gpu_cache_file);
        }
    }
    free(data);
}

static void vulkan_pipeline_cache_save() {
    vk_pipeline_cache_dirty = 0;
    size_t size = 0;
    if (!vk_pipeline_cache || !zox_gpu_cache_file[0] ||
        vkGetPipelineCacheData(vk_device, vk_pipeline_cache, &size, NULL) != VK_SUCCESS || !size) {
        return;
    }
    void* data = malloc(size);
    FILE* file = vkGetPipelineCacheData(vk_device, vk_pipeline_cache, &size, data) == VK_SUCCESS ?
        fopen(zox_gpu_cache_file, "wb") : NULL;
    if (file) {
        fwrite(data, 1, size, file);
        fclose(file);
    }
    free(data);
}

// each frame (vulkan_frame_begin): the file read in once known, the cache written once quiet after new pipelines
void vulkan_pipeline_cache_sync() {
    if (!zox_gpu_cache_file[0]) {
        return;
    }
    if (!vk_pipeline_cache_read) {
        vulkan_pipeline_cache_load();
    }
    if (vk_pipeline_cache_dirty && get_time_ms() - vk_pipeline_cache_made > vk_pipeline_cache_save_after) {
        vulkan_pipeline_cache_save();
    }
}

void vulkan_dispose_pipeline_cache() {
    if (vk_pipeline_cache_dirty) {
        vulkan_pipeline_cache_save();
    }
    vk_pipeline_cache_read = 0;
    if (vk_pipeline_cache) {
        vkDestroyPipelineCache(vk_device, vk_pipeline_cache, NULL);
        vk_pipeline_cache = VK_NULL_HANDLE;
    }
}

VkPipeline vulkan_create_pipeline(const vk_program* program, const vk_pipeline_key* key) {
    const VkPipelineShaderStageCreateInfo stages[2] = {
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = program->modules[0], .pName = "main" },
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = program->modules[1], .pName = "main" },
    };
    // one binding an input, as gl's attributes each read their own buffer
    VkVertexInputBindingDescription bindings[vk_slots_max];
    VkVertexInputAttributeDescription attributes[vk_slots_max];
    for (int i = 0; i < key->inputs_count; i++) {
        bindings[i] = (VkVertexInputBindingDescription) { i, key->inputs[i].stride,
            key->inputs[i].instanced ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX };
        attributes[i] = (VkVertexInputAttributeDescription) { key->inputs[i].location, i, key->inputs[i].format, 0 };
    }
    const VkPipelineVertexInputStateCreateInfo input = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = key->inputs_count,
        .pVertexBindingDescriptions = bindings,
        .vertexAttributeDescriptionCount = key->inputs_count,
        .pVertexAttributeDescriptions = attributes,
    };
    const VkPrimitiveTopology topologies[3] = { VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
        VK_PRIMITIVE_TOPOLOGY_POINT_LIST };
    const VkPipelineInputAssemblyStateCreateInfo assembly = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = topologies[key->topology],
    };
    const VkPipelineViewportStateCreateInfo viewport = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1,
    };
    // gl's front faces are counter clockwise; the flipped viewport keeps them so on screen, a render texture's
    // unflipped one (gl's rows, bottom first) turns them clockwise; a y flipped projection (front_clockwise) turns
    // them again
    const VkPipelineRasterizationStateCreateInfo raster = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = key->cull ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE,
        .frontFace = (key->target != 0) != key->front_clockwise ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .depthBiasEnable = key->depth_bias,
        .lineWidth = 1,
    };
    const VkPipelineMultisampleStateCreateInfo multisample = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
    };
    const VkPipelineDepthStencilStateCreateInfo depth = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = key->depth_test,
        .depthWriteEnable = key->depth_write,
        .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
    };
    const VkPipelineColorBlendAttachmentState blend_attachment = {
        .blendEnable = key->blend != 0,
        // 3 multiplies: what's there times the colour (gl's DST_COLOR, ZERO)
        .srcColorBlendFactor = key->blend == 3 ? VK_BLEND_FACTOR_DST_COLOR : key->blend == 2 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor = key->blend == 3 ? VK_BLEND_FACTOR_ZERO : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = key->blend == 3 ? VK_BLEND_FACTOR_DST_ALPHA : key->blend == 2 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA,
        .dstAlphaBlendFactor = key->blend == 3 ? VK_BLEND_FACTOR_ZERO : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = key->color_write ? 0xF : 0,
    };
    // a render texture's pass has the outline mask too (integer: never blended), written by outlined models only
    const VkPipelineColorBlendAttachmentState blend_attachments[2] = { blend_attachment, {
        .colorWriteMask = key->mask ? VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT : 0 } };
    const VkPipelineColorBlendStateCreateInfo blend = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = key->target && vk_outlines ? 2 : 1,
        .pAttachments = blend_attachments,
    };
    const VkDynamicState dynamics[4] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_LINE_WIDTH, VK_DYNAMIC_STATE_DEPTH_BIAS };
    const VkPipelineDynamicStateCreateInfo dynamic = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = 4,
        .pDynamicStates = dynamics,
    };
    const VkGraphicsPipelineCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = 2,
        .pStages = stages,
        .pVertexInputState = &input,
        .pInputAssemblyState = &assembly,
        .pViewportState = &viewport,
        .pRasterizationState = &raster,
        .pMultisampleState = &multisample,
        .pDepthStencilState = &depth,
        .pColorBlendState = &blend,
        .pDynamicState = &dynamic,
        .layout = program->layout,
        .renderPass = key->views ? (key->target ? vk_pass_texture_views_begin[key->target - 1] : vk_pass_views) :
            key->target ? vk_pass_texture_begin[key->target - 1] : vk_pass_clear,
    };
    VkPipeline pipeline = VK_NULL_HANDLE;
    const double begin = get_time_ms();
    vulkan_check(vkCreateGraphicsPipelines(vk_device, vulkan_pipeline_cache(), 1, &info, NULL, &pipeline),
        "vkCreateGraphicsPipelines");
    zox_gpu_waited("pipeline made", begin);  // the driver's compile, in the frame's waits (the profile's)
    vk_pipeline_cache_dirty = 1;
    vk_pipeline_cache_made = get_time_ms();
    return pipeline;
}

// workers share programs' pipelines: found and made under vk_lock
VkPipeline vulkan_pipeline_of(vk_program* program, const vk_pipeline_key* key) {
    pthread_mutex_lock(&vk_lock);
    VkPipeline pipeline = VK_NULL_HANDLE;
    for (int i = 0; i < program->pipelines_count && !pipeline; i++) {
        if (memcmp(&program->pipelines[i].key, key, sizeof(vk_pipeline_key)) == 0) {
            pipeline = program->pipelines[i].pipeline;
        }
    }
    if (!pipeline) {
        pipeline = vulkan_create_pipeline(program, key);
        if (pipeline) {
            program->pipelines = realloc(program->pipelines, sizeof(vk_pipeline) * (program->pipelines_count + 1));
            program->pipelines[program->pipelines_count++] = (vk_pipeline) { *key, pipeline };
        }
    }
    pthread_mutex_unlock(&vk_lock);
    return pipeline;
}

// viewport (gl's flipped: y from the bottom, a negative height), scissor, line width, depth bias
void vulkan_set_dynamic(VkCommandBuffer commands) {
    const float height = vk_target_extent.height;
    const float4 gl = vk_ctx->viewport_set ? vk_ctx->viewport : (float4) { 0, 0, vk_target_extent.width, height };
    // the frame's image flipped to gl's y up; a render texture not, its rows bottom first as gl's are sampled
    const VkViewport viewport = vk_target_texture ? (VkViewport) { gl.x, gl.y, gl.z, gl.w, 0, 1 } :
        (VkViewport) { gl.x, height - gl.y, gl.z, -gl.w, 0, 1 };
    VkRect2D scissor = { { 0, 0 }, vk_target_extent };
    if (vk_ctx->scissor_set) {
        const int4 r = vk_ctx->scissor;
        const int top = vk_target_texture ? r.y : (int) vk_target_extent.height - r.y - r.w;
        const int left = int_max(0, int_min(r.x, vk_target_extent.width));
        const int bottom = int_max(0, int_min(top + r.w, vk_target_extent.height));
        scissor.offset = (VkOffset2D) { left, int_max(0, int_min(top, vk_target_extent.height)) };
        scissor.extent = (VkExtent2D) { int_max(0, int_min(r.x + r.z, vk_target_extent.width) - left),
            int_max(0, bottom - scissor.offset.y) };
    }
    vkCmdSetViewport(commands, 0, 1, &viewport);
    vkCmdSetScissor(commands, 0, 1, &scissor);
    vkCmdSetLineWidth(commands, vk_wide_lines ? vk_ctx->line_width : 1);
    vkCmdSetDepthBias(commands, vk_ctx->bias_units, 0, vk_ctx->bias_factor);
    vk_ctx->dynamic_dirty = 0;
}

// a texture unit's image for a sampler (fun/targets.c)
VkDescriptorImageInfo vulkan_unit_image(byte unit);

// the program's uniforms (each stage's default block, its named blocks) and texture
byte vulkan_bind_descriptors(uint id, vk_program* program, VkCommandBuffer commands) {
    vk_program_state* state = vulkan_program_state(id, program);
    VkBuffer buffers[vk_slots_max + 2];
    uint offsets[vk_slots_max + 2];
    int sizes[vk_slots_max + 2];
    int bindings[vk_slots_max + 2];
    int count = 0;
    for (byte s = 0; s < 2; s++) {
        if (!state->data[s]) {
            continue;
        }
        if (state->data_dirty[s] || state->data_epoch[s] != vk_ring_epoch) {
            if (!vulkan_ring_push(state->data[s], program->data_size[s], &state->data_ring[s], &state->data_offset[s])) {
                return 0;
            }
            state->data_epoch[s] = vk_ring_epoch;
            state->data_dirty[s] = 0;
        }
        buffers[count] = state->data_ring[s];
        offsets[count] = state->data_offset[s];
        sizes[count] = program->data_size[s];
        bindings[count++] = s ? vk_binding_fragment_block : vk_binding_vertex_block;
    }
    for (int b = 0; b < program->blocks_count; b++) {
        const vk_block* block = &program->blocks[b];
        vk_buffer* buffer = block->point >= 0 && block->point < vk_slots_max ? vk_buffer_of(vk_ubo_points[block->point]) : NULL;
        if (!buffer || !vulkan_ubo_ring(buffer, &buffers[count], &offsets[count])) {
            return 0;
        }
        sizes[count] = block->size;
        bindings[count++] = block->binding;
    }
    // each sampler's image by its unit: 0 the bound texture, past it a render camera's depth or outline mask
    VkDescriptorImageInfo images[vk_slots_max];
    for (int i = 0; i < program->samplers_count; i++) {
        images[i] = vulkan_unit_image(program->sampler_units[i]);
    }
    byte reuse = state->set && state->set_epoch == vk_ring_epoch;
    for (int i = 0; reuse && i < program->samplers_count; i++) {
        reuse = state->set_views[i] == images[i].imageView;
    }
    for (int i = 0; reuse && i < count; i++) {
        reuse = state->set_buffers[i] == buffers[i];
    }
    if (!reuse) {
        state->set = vulkan_allocate_set(program->set_layout);
        if (!state->set) {
            return 0;
        }
        VkDescriptorBufferInfo buffer_infos[vk_slots_max + 2];
        VkWriteDescriptorSet writes[vk_slots_max * 2 + 2];
        int writes_count = 0;
        for (int i = 0; i < count; i++) {
            buffer_infos[i] = (VkDescriptorBufferInfo) { buffers[i], 0, sizes[i] };
            writes[writes_count++] = (VkWriteDescriptorSet) {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = state->set, .dstBinding = bindings[i],
                .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
                .pBufferInfo = &buffer_infos[i] };
            state->set_buffers[i] = buffers[i];
        }
        for (int i = 0; i < program->samplers_count; i++) {
            writes[writes_count++] = (VkWriteDescriptorSet) {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = state->set,
                .dstBinding = program->samplers[i], .descriptorCount = 1,
                .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &images[i] };
            state->set_views[i] = images[i].imageView;
        }
        vkUpdateDescriptorSets(vk_device, writes_count, writes, 0, NULL);
        state->set_epoch = vk_ring_epoch;
    }
    vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, program->layout, 0, 1, &state->set,
        count, offsets);
    return 1;
}

// everything a draw needs bound; vertices and instances size client arrays (copied to the ring), 0 to skip it
byte vulkan_draw_begin(byte topology, uint vertices, uint instances) {
    vk_program* program = vk_program_of(vk_ctx->program_bound);
    if (!program || !vulkan_frame_begin()) {
        return 0;
    }
    const VkCommandBuffer commands = vk_ctx->commands;
    const ulong serial = vk_serial_recording();
    vk_pipeline_key key;
    memset(&key, 0, sizeof(key));
    key.topology = topology;
    key.target = vk_target_texture;
    key.views = vk_target_views;
    key.frame_format = vk_target_texture ? 0 : vk_color_format;
    key.blend = vk_ctx->blend;
    key.depth_test = vk_ctx->depth_test;
    key.depth_write = vk_ctx->depth_test && vk_ctx->depth_write;     // gl writes no depth with its test off
#ifdef zox_tests
    static byte no_cull = 255;
    if (no_cull == 255) {
        no_cull = getenv("ZOX_VK_NOCULL") != NULL;
    }
    key.cull = vk_ctx->cull && topology == vk_topology_triangles && !no_cull;
#else
    key.cull = vk_ctx->cull && topology == vk_topology_triangles;
#endif
    key.front_clockwise = key.cull && vk_ctx->front_clockwise;     // only a culled pipeline's winding matters
    key.color_write = vk_ctx->color_write;
    key.mask = vk_target_texture && vk_ctx->outline_mask;
    key.depth_bias = topology == vk_topology_triangles ? vk_ctx->bias_fill : topology == vk_topology_lines ? vk_ctx->bias_lines : 0;
    key.inputs_count = program->inputs_count;
    VkBuffer buffers[vk_slots_max];
    VkDeviceSize offsets[vk_slots_max];
    for (int i = 0; i < program->inputs_count; i++) {
        const int location = program->inputs[i].value;
        const vk_attribute* attribute = location < vk_slots_max ? &vk_ctx->attributes[location] : NULL;
        key.inputs[i].location = location;
        if (!attribute || !attribute->enabled) {
            // gl reads a constant for an input with no attribute: zeros here
            key.inputs[i].format = VK_FORMAT_R32G32B32A32_SFLOAT;
            buffers[i] = vk_zeros;
            offsets[i] = 0;
            continue;
        }
        const uint stride = attribute->stride ? attribute->stride : vulkan_format_size(attribute->format);
        key.inputs[i].format = attribute->format;
        key.inputs[i].stride = stride;
        key.inputs[i].instanced = attribute->divisor > 0;
        if (attribute->buffer) {
            vk_buffer* buffer = vk_buffer_of(attribute->buffer);
            if (!buffer || !buffer->buffer) {
                return 0;
            }
            buffer->used = serial;
            buffers[i] = buffer->buffer;
            offsets[i] = buffer->offset + (VkDeviceSize) (size_t) attribute->pointer;
        } else {
            // client memory: what this draw reads of it, copied now
            const uint count = attribute->divisor ? instances : vertices;
            const VkDeviceSize bytes = count ? (VkDeviceSize) (count - 1) * stride + vulkan_format_size(attribute->format) : 0;
            uint offset = 0;
            if (!attribute->pointer || !bytes || !vulkan_ring_push(attribute->pointer, bytes, &buffers[i], &offset)) {
                return 0;
            }
            offsets[i] = offset;
        }
    }
    const VkPipeline pipeline = vulkan_pipeline_of(program, &key);
    if (!pipeline) {
        return 0;
    }
    if (!vulkan_bind_descriptors(vk_ctx->program_bound, program, commands)) {
        return 0;
    }
    if (pipeline != vk_ctx->pipeline_bound) {
        vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        vk_ctx->pipeline_bound = pipeline;
    }
    if (vk_ctx->dynamic_dirty) {
        vulkan_set_dynamic(commands);
    }
    if (program->inputs_count) {
        vkCmdBindVertexBuffers(commands, 0, program->inputs_count, buffers, offsets);
    }
    return 1;
}

// an indexed draw from the bound element buffer
void vulkan_draw_indexed(byte topology, uint indices, uint instances) {
    vk_buffer* elements = vk_buffer_of(vk_ctx->element_bound);
    if (!indices || !instances || !elements || !elements->buffer || !vulkan_draw_begin(topology, 0, instances)) {
        return;
    }
    const VkCommandBuffer commands = vk_ctx->commands;
    elements->used = vk_serial_recording();
    vkCmdBindIndexBuffer(commands, elements->buffer, elements->offset, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(commands, indices, instances, 0, 0, 0);
    zox_gpu_drew(indices, instances);
}

void vulkan_draw(byte topology, uint vertices, uint instances) {
    if (!vertices || !instances || !vulkan_draw_begin(topology, vertices, instances)) {
        return;
    }
    vkCmdDraw(vk_ctx->commands, vertices, instances, 0, 0);
    zox_gpu_drew(vertices, instances);
}

static inline void zox_gpu_render(gsizei length) {
    vulkan_draw_indexed(vk_topology_triangles, length, 1);
}

static inline void zox_gpu_render3(gsizei length) {
    vulkan_draw_indexed(zox_render_lines ? vk_topology_lines : vk_topology_triangles, length, 1);
}

static inline void zox_gpu_render_as_lines(gsizei length) {
    vulkan_draw_indexed(vk_topology_lines, length, 1);
}

static inline void zox_gpu_render_triangles_instanced(gsizei indicies, gsizei length) {
    vulkan_draw_indexed(vk_topology_triangles, indicies, length);
}

// triangles from their vertex shader alone, no vertex or index buffer (a fullscreen pass, gl_VertexID)
static inline void zox_gpu_render_triangles(gsizei vertices) {
    vulkan_draw(vk_topology_triangles, vertices, 1);
}

static inline void zox_gpu_render_points(gsizei length) {
    vulkan_draw(vk_topology_points, length, 1);
}

static inline void zox_gpu_render_points_instanced(gsizei length) {
    vulkan_draw(vk_topology_points, 1, length);
}

static inline void zox_gpu_render_lines(gsizei length) {
    vulkan_draw(vk_topology_lines, length, 1);
}

static inline void zox_gpu_render_lines_instanced(gsizei count) {
    vulkan_draw(vk_topology_lines, 2, count);
}
