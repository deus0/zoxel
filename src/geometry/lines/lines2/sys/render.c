#ifdef zox_tests
uint line2d_world_total = 0;
uint line2d_ui_total = 0;
#endif

// cache camera?? todo: refactor!
void line2D_render_iteration(iter *it, byte is_element_line) {
    byte dbg_log = 0;
    // an element's line at its layer's ui depth (rendering2 render_ui.c steps 3 a layer): at 1 a step, a line over a
    //  window's body was drawn under it (the nodegraph view's links)
    float depth_per_layer = is_element_line ? 3 * zox_depth_per_layer : zox_depth_per_layer;
    float depth_begin = depth_per_layer;
    byte clipped = 0;
    // gl settings
    zox_gpu_enable_blend();
    if (zox_new_ui_renderer) {
        zox_gpu_enable_depth_test();
    }
    zox_sys_world();
    // material
    const MaterialLine2D* line2D = zox_valid(material_line2D) ? zox_get(material_line2D, MaterialLine2D) : NULL;
    if (!line2D) {
        zox_gpu_disable_blend();
        if (zox_new_ui_renderer) {
            zox_gpu_disable_depth_test();
        }
        return;
    }
    zox_gpu_material(zox_getv(material_line2D, MaterialGPULink));
    zox_gpu_enable_attribute(line2D->position);
    zox_gpu_float4x4(line2D->camera_matrix, render_camera_matrix);
    zox_sys_begin();
    zox_sys_in(LinePoints2);
    zox_sys_in(LineThickness);
    zox_sys_in(Color);
    zox_sys_in(Layer);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Layer, layer);
        zox_sys_i(LinePoints2, line);
        zox_sys_i(LineThickness, thickness);
        zox_sys_i(Color, line_color);
        if (is_element_line != zox_has(e, ElementLine2D)) {
            continue;
        }
        if (is_element_line) {
            if (zox_has(e, Invisible) && zox_getv(e, Invisible)) {
                continue;
            }
            if (!zox_new_ui_renderer && layer->value != renderer_layer) {
                continue; // render per layer
            }
            entity root_camera = zox_get_mesh2_camera(world, e);
            if (root_camera != renderer_camera) {
                continue;
            }
            const int4* clip = get_layout_clip(world, e);
            if (clip) {
                const int2 viewport_position = zox_getv(renderer_camera, ScreenPosition);
                const int2 viewport_size = zox_getv(renderer_camera, PixelSize);
                const int4 bounds = intersect_layout_clips(*clip, (int4) { 0, viewport_size.x, 0, viewport_size.y });
                if (bounds.x >= bounds.y || bounds.z >= bounds.w) {
                    continue;
                }
                zox_gpu_scissor(&(int4) { bounds.x + viewport_position.x, bounds.z + viewport_position.y,
                    bounds.y - bounds.x, bounds.w - bounds.z });
                clipped = 1;
            } else if (clipped) {
                zox_gpu_scissor(NULL);
                clipped = 0;
            }
        }
        float depth = depth_begin + layer->value * depth_per_layer;
        zox_gpu_float(line2D->depth, depth);
        zox_gpu_line_thickness(thickness->value);
        // zox_gpu_set_attribute_float2(line2D->position, &line);
        float values[] = { line->start.x, line->start.y, line->end.x, line->end.y };
        zox_gpu_set_attribute_float2(line2D->position, values);
        /*float values[] = {
            line->value.x,
            line->value.y,
            depth,
            line->value.z,
            line->value.w,
            depth
        };
        zox_gpu_set_attribute_float3(line2D->position, values);*/
        float4 color_f4 = color_to_float4(line_color->value);
        zox_gpu_float4(line2D->color, color_f4);
        zox_gpu_render_lines(2);
#ifdef zox_tests
        if (is_element_line) {
            line2d_ui_total++;
        } else {
            line2d_world_total++;
        }
#endif
        if (dbg_log) {
            zox_log("Rendered Line2 [%s] Layer [%i]", zox_getn(e), layer->value);
        }
        // zox_log("   - [%fx%f] -> [%fx%f]", lineData2D->value.x, lineData2D->value.y, lineData2D->value.z, lineData2D->value.w)
        // zox_log("line_color: %ix%ix%ix%i", line_color->value.r, line_color->value.g, line_color->value.b, line_color->value.a);
        // zox_log("color_f4: %fx%fx%fx%f", color_f4.x, color_f4.y, color_f4.z, color_f4.w);
    }
    if (clipped) {
        zox_gpu_scissor(NULL);
    }
    zox_gpu_disable_attribute(line2D->position);
    zox_disable_material();
    zox_gpu_disable_blend();
    if (zox_new_ui_renderer) {
        zox_gpu_disable_depth_test();
    }
}

void line2d_render_system(iter* it) {
    zox_sys_on_begin();
    line2D_render_iteration(it, 0);
    zox_sys_on_end();
} zoxd_system(line2d_render_system);

void element_line2d_render_system(iter* it) {
    zox_sys_on_begin();
    line2D_render_iteration(it, 1);
    zox_sys_on_end();
} zoxd_system(element_line2d_render_system);
