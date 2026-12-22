/*
 *  Zox UI Renderer!
 *
 *  NOTE: We are caching the render queue in each system process (flecs processes multiple system calls per table)
 *  NOTE: This is also collected per camera too as they can have their own render data collected
 *  NOTE: The render pass will switch materials for unique ones when needed
 *  NOTE: Uses sorted transparency calls with depth testing for rendering
 *
*/
typedef struct {
    entity e;
    entity material;
    float alpha;
    float brightness;
    float4x4 matrix;
    guint2 mesh;
    guint uvs;
    guint texture;
    float mask;
    color fill;
    color outline;
} ui_render_data;

typedef struct {
    ui_render_data* data;
    int count, capacity;
} ui_render_queue;

ui_render_queue zox_ui_render_queue[max_layers2D];
entity shader_matrixui = 0;
entity material_matrixui = 0;
#ifdef zox_tests
uint zox_tst_ui_render_passes = 0;
#endif

static inline void clear_ui_layers() {
    for (int i = 0; i < max_layers2D; i++) {
        zox_ui_render_queue[i].count = 0;
    }
}

static void dispose_ui_layers(ecs* world, void* context) {
    (void) world;
    (void) context;
    for (int i = 0; i < max_layers2D; i++) {
        free(zox_ui_render_queue[i].data);
        zox_ui_render_queue[i] = (ui_render_queue) { 0 };
    }
}

entity spawn_material_matrixui(ecs* world) {
    material_matrixui = spawn_material_request(world, "material_matrixui", "matrixui.vert", "ui.frag");
    if (material_matrixui) {
        shader_matrixui = zox_get_link(world, material_matrixui, ShaderLink);
        zox_add(material_matrixui, attributes_matrixui);
    }
    return material_matrixui;
}

static void material_matrixui_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const attributes_matrixui data = create_attributes_matrixui(zox_getv(e, MaterialGPULink));
        zox_set_data(e, attributes_matrixui, data);
    }
}

// a render texture's pass: its camera's effects, the tonemap, outlines (rendering/cameras/post_processing/fun/pass.c,
//  included after)
byte render_texture_post(ecs* world, entity render_texture, entity material);

void render_uis(ecs* world, ui_render_queue* uis, int2 viewport_position, int2 viewport_size) {
    byte clipped = 0;
    int4 previous_clip = { 0 };
    byte dbg_log = 0;
    float depth_per_layer = 3 * zox_depth_per_layer;
    float depth_begin = depth_per_layer;
    const attributes_matrixui* attributes = NULL;
    entity material = 0;
    if (dbg_log) {
        zox_log("Rendering UI [%i] Layers", max_layers2D);
    }
    for (int layer = 0; layer < max_layers2D; layer++) {
        ui_render_queue* queue = &uis[layer];
        if (dbg_log && queue->count) {
            zox_log(" - Layer [%i] x[%i]", layer, queue->count);
        }
        for (int j = 0; j < queue->count; j++) {
            ui_render_data data = queue->data[j];
            // --nohud: only the game view (the canvas' render texture), for screenshots of the world
            if (nohud && !zox_has(data.e, RenderTexture)) {
                continue;
            }
            entity new_material = data.material;
            // NOTE: Sets the material here
            if (material != new_material) {
#ifdef zox_safety_checks
                if (!zox_valid(new_material)) {
                    zox_loge("Invalid UI Material TransformUI");
                    continue;
                }
                if (!zox_has(new_material, attributes_matrixui)) {
                    zox_loge("[%s] has Invalid UI Material [%s] no [attributes_matrixui]", zox_getn(data.e), zox_getn(new_material));
                    continue;
                }
#endif
                material = new_material;
                attributes = zox_get(material, attributes_matrixui);
                guint material_id = zox_getv(material, MaterialGPULink);
                zox_gpu_material(material_id);
                zox_gpu_float4x4(attributes->camera_matrix, render_camera_matrix);
                // its own premultiplied (ui.frag), render textures' straight
                if (material == material_matrixui) {
                    zox_gpu_enable_blend_premultiplied();
                } else {
                    zox_gpu_enable_blend();
                }
                zox_gpu_enable_depth_test();
                zox_gpu_set_depth_mask(0);
            }
            // NOTE: Material might of not been set
            if (!material) {
                continue;
            }
            const int4* clip = get_layout_clip(world, data.e);
            if (clip) {
                const int4 bounds = intersect_layout_clips(*clip,
                    (int4) { 0, viewport_size.x, 0, viewport_size.y });
                if (bounds.x >= bounds.y || bounds.z >= bounds.w) {
                    continue;
                }
                if (!clipped || !int4_equals(previous_clip, bounds)) {
                    const int4 scissor = { bounds.x + viewport_position.x, bounds.z + viewport_position.y,
                        bounds.y - bounds.x, bounds.w - bounds.z };
                    zox_gpu_scissor(&scissor);
                    previous_clip = bounds;
                    clipped = 1;
                }
            } else if (clipped) {
                zox_gpu_scissor(NULL);
                clipped = 0;
            }
            // Set layer depth
            float4x4 matrix2 = data.matrix;
            matrix2.w.z = depth_begin + layer * depth_per_layer;
            // per mesh data
            zox_gpu_bind_buffer_element(data.mesh.x);
            zox_gpu_bind_texture(data.texture);
            zox_gpu_int(attributes->texture, 0);
            zox_gpu_bind_buffer_array(data.mesh.y);
            zox_gpu_enable_attribute_float2(attributes->vertex_position);
            zox_gpu_bind_buffer_array(data.uvs);
            zox_gpu_enable_attribute_float2(attributes->vertex_uv);
            zox_gpu_float4x4(attributes->matrix, matrix2);
            zox_gpu_float(attributes->brightness, data.brightness);
            zox_gpu_float(attributes->alpha, data.alpha);
            zox_gpu_float(attributes->mask, data.mask);
            if (data.mask) {
                zox_gpu_float4(attributes->fill_color, color_to_float4(data.fill));
                zox_gpu_float4(attributes->outline_color, color_to_float4(data.outline));
            }
            const byte outlines = zox_has(data.e, RenderTexture) && render_texture_post(world, data.e, material);
            zox_gpu_render(6);
            if (outlines) {
                // let go of the camera's depth and mask: its next draw writes them
                zox_gpu_bind_texture_unit(1, 0);
                zox_gpu_bind_texture_unit(2, 0);
            }
            if (dbg_log) {
                zox_log("   -- [%s] at L[%i] Depth [%f]", zox_getn(data.e), layer, matrix2.w.z);
                if (dbg_log >= 2) {
                    zox_log("- Brightness [%f] Alpha [%f]", data.brightness, data.alpha);
                    zox_log("- GPU: Mesh [%ix%i] UVs [%i] Texture [%i]", data.mesh.x, data.mesh.y, data.uvs, data.texture);
                }
            }
        }
    }
    if (clipped) {
        zox_gpu_scissor(NULL);
    }
    if (material) {
        zox_gpu_disable_attribute(attributes->vertex_uv);
        zox_gpu_disable_attribute(attributes->vertex_position);
        zox_gpu_reset_mesh();
        zox_gpu_reset_texture();
        zox_disable_material();
        zox_gpu_disable_blend();
        zox_gpu_disable_depth_test();
        zox_gpu_set_depth_mask(1);
    }
#ifdef zox_tests
    zox_tst_ui_render_passes++;
#endif
}

// NOTE: Collects our Render Queue for UIs
void element_render_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    entity base_material = material_matrixui;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TransformMatrix);
    zox_sys_in(Layer);
    zox_sys_in(Brightness);
    zox_sys_in(Alpha);
    zox_sys_in(MeshGPULink);
    zox_sys_in(UvsGPULink);
    zox_sys_in(TextureGPULink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Layer, layer);
        zox_sys_i(Alpha, alpha);
        zox_sys_i(Brightness, brightness);
        zox_sys_i(TransformMatrix, matrix);
        zox_sys_i(MeshGPULink, mesh);
        zox_sys_i(UvsGPULink, uvs);
        zox_sys_i(TextureGPULink, texture);
        if (!alpha->value ||
            (zox_has(e, MeshRenderCount) && !zox_getv(e, MeshRenderCount))) {
            continue;
        }
        // Filter our camera
        entity render_camera = zox_get_mesh2_camera(world, e);
        if (render_camera != renderer_camera) {
            if (dbg_log) {
                zox_logw("Not Rendering [%s] at L[%i], Cameras [%s]:[%s]", zox_getn(e), layer, zox_getn(render_camera), zox_getn(renderer_camera));
            }
            continue;
        }
#ifdef zox_safety_checks
        if (!mesh->value.x || !mesh->value.y || !uvs->value || !texture->value) {
            if (dbg_log) {
                zox_logw("Mesh Invalid [%s] at L[%i]", zox_get_name(e), layer);
            }
            continue;
        }
#endif
        ui_render_queue* queue = &zox_ui_render_queue[layer->value];
        entity material = zox_get_link(world, e, MaterialLink);
        if (!material) {
            material = base_material;
        }
        // entity material = zox_has(e, MaterialLink) ? zox_getv(e, MaterialLink) : base_material;
        if (!zox_valid(material)) {
            continue;
        }
        if (queue->count == queue->capacity) {
            const int capacity = queue->capacity ? queue->capacity * 2 : 128;
            ui_render_data* data = realloc(queue->data, sizeof(*data) * capacity);
            if (!data) {
                zox_loge("Cannot grow UI render layer %u to %d elements", layer->value, capacity);
                continue;
            }
            queue->data = data;
            queue->capacity = capacity;
        }
        ui_render_data data = {
            .e = e,
            .material = material,
            .alpha = alpha->value,
            .brightness = brightness->value,
            .matrix = matrix->value,
            .mesh = mesh->value,
            .uvs = uvs->value,
            .texture = texture->value,
            .mask = ui_mask_uniform(world, e),
        };
        if (data.mask) {
            data.fill = zox_getv(e, FillColor);
            data.outline = zox_getv(e, OutlineColor);
        }
        queue->data[queue->count] = data;
        queue->count++;
    }
    zox_sys_on_end();
} zoxd_system(element_render_system);

