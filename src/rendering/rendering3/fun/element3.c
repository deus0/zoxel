// drawing 3D ui elements (textured quads), canvas by canvas (ui/canvas3/sys/render.c): depth tested against the
//  world, their layers in order, see doc/modules/uis.md

float element3_brightness = 1;   // the 3D uis' brightness, all of them (a label fading in from the dark: XR loading)
float element3_alpha = 1;        // the canvas being drawn's fade (canvas3_render_system: its DistanceFade)

// starts drawing them: the textured material, blending, depth tested; returns its attributes, NULL without it
const MaterialTextured3D* element3_draw_begin(ecs* world) {
    if (!material_element3) {
        return NULL;
    }
    const MaterialTextured3D* attributes = zox_get(material_element3, MaterialTextured3D);
    zox_gpu_enable_blend_premultiplied();    // ui3D.frag's
    zox_gpu_enable_depth_test();
    zox_gpu_layered_begin();    // over what they lie on: a sign's text
    zox_gpu_material(zox_getv(material_element3, MaterialGPULink));
    zox_gpu_float(attributes->brightness, element3_brightness);
    zox_gpu_float(attributes->alpha_cutoff, 0);
    element3_alpha = 1;
    return attributes;
}

#define element3_unclipped ((float4) { -1e9f, 1e9f, -1e9f, 1e9f })

// its LayoutClip (canvas pixels, a masked list's: ui/masks) in its mesh's plane, metres off its centre as its vertices
//  (layout3_mesh_update_system): left, right, bottom, top; unclipped without one
float4 element3_clip(ecs* world, entity e) {
    const int4* clip = get_layout_clip(world, e);
    const entity canvas = clip ? zox_get_parent_by_id(world, e, zox_id(Canvas3)) : 0;
    if (!zox_valid(canvas) || !zox_has(e, Position3D)) {
        return element3_unclipped;
    }
    const float2 size = int2_to_float2(zox_getv(canvas, LayoutSize));
    const float3 scale = zox_has(canvas, Scale3) ? zox_getv(canvas, Scale3) : float3_single(zox_getv(canvas, Scale1));
    const float2 metres = { scale.x / size.y, scale.y / size.y };
    const float3 at = float4_rotate_float3(quaternion_inverse(zox_getv(canvas, Rotation3D)),
        float3_sub(zox_getv(e, Position3D), zox_getv(canvas, Position3D)));
    return (float4) {
        (clip->x - size.x * 0.5f) * metres.x - at.x, (clip->y - size.x * 0.5f) * metres.x - at.x,
        (clip->z - size.y * 0.5f) * metres.y - at.y, (clip->w - size.y * 0.5f) * metres.y - at.y };
}

// a billboard turned from the camera it faces (billboard_system, the closest) to the one drawing it (split screen):
//  its world back into its frame, then out with this camera's rotation; 0 if it faces this one already
static inline byte element3_billboard_turn(ecs* world, entity canvas, float4x4* turn) {
    if (!zox_has(canvas, ElementBillboard) || !zox_valid(renderer_camera) || !zox_has(renderer_camera, Rotation3D)) {
        return 0;
    }
    const float4 built = zox_getv(canvas, Rotation3D);
    const float4 camera = quaternion_without_roll(zox_getv(renderer_camera, Rotation3D));
    if (float4_equals(built, camera)) {
        return 0;
    }
    const float3 position = zox_getv(canvas, Position3D);
    *turn = float4x4_multiply(float4x4_inverse(float4x4_transform(position, built)), float4x4_transform(position, camera));
    return 1;
}

// an element as drawn: gathered once a canvas (element3_prepare), drawn twice, its colour then its depth
typedef struct {
    float4x4 mvp;
    float4 clip;
    float4 fill;
    float4 outline;
    float brightness;
    float mask;
    uint indices, vertices, uvs, colors, texture, count;
} element3_drawn;

// one element, if it's shown and on the gpu; turn: a billboard's, to face this camera (NULL none)
byte element3_prepare(ecs* world, entity e, const float4x4* turn, element3_drawn* d) {
    if (zox_has(e, Invisible) || (zox_has(e, Alpha) && !zox_getv(e, Alpha))) {
        return 0;
    }
    const MeshGPULink* mesh_link = zox_get(e, MeshGPULink);
    d->indices = mesh_link->value.x;
    d->vertices = mesh_link->value.y;
    d->uvs = zox_getv(e, UvsGPULink);
    d->colors = zox_getv(e, ColorsGPULink);
    // what's uploaded: drawn before its upload, its 6 indices overran empty buffers (webgl refused it)
    d->count = zox_getv(e, MeshRenderCount);
    // its texture, or the one it links (a glyph mapped text's glyph map: ui texts' TextGlyphMap)
    const entity owner = zox_has(e, TextureGPULink) ? e : zox_get_link(world, e, MeshTextureLink);
    d->texture = zox_valid(owner) ? zox_getv(owner, TextureGPULink) : 0;
    if (!d->indices || !d->vertices || !d->uvs || !d->colors || !d->count || !d->texture) {
        return 0;
    }
    float4x4 model = zox_getv(e, TransformMatrix);
    if (turn) {
        model = float4x4_multiply(model, *turn);
    }
    d->mvp = float4x4_multiply(model, render_camera_matrix);
    // its own brightness (a selected icon brighter: SelectedBrighter, as a 2D one's) on all of theirs
    d->brightness = element3_brightness * (zox_has(e, Brightness) ? zox_getv(e, Brightness) : 1);
    d->mask = ui_mask_uniform(world, e);
    if (d->mask) {
        d->fill = color_to_float4(zox_getv(e, FillColor));
        d->outline = color_to_float4(zox_getv(e, OutlineColor));
    }
    d->clip = element3_clip(world, e);
    return 1;
}

// its colour, or its depth (depth_only: what tints it isn't set)
void element3_draw(const MaterialTextured3D* attributes, const element3_drawn* d, byte depth_only) {
    zox_gpu_float4x4(attributes->mvp_matrix, d->mvp);
    zox_gpu_float(attributes->mask, d->mask);
    if (!depth_only) {
        zox_gpu_float(attributes->brightness, d->brightness);
    }
    if (d->mask) {
        zox_gpu_float4(attributes->fill_color, d->fill);
        zox_gpu_float4(attributes->outline_color, d->outline);
    }
    zox_gpu_float4(attributes->clip, d->clip);
    zox_gpu_bind_buffer_element(d->indices);
    opengl_enable_vertex_buffer(attributes->vertex_position, d->vertices);
    opengl_enable_uv_buffer(attributes->vertex_uv, d->uvs);
    opengl_enable_color_buffer(attributes->vertex_color, d->colors);
    zox_gpu_bind_texture(d->texture);
    zox_gpu_render3(d->count);
    zox_drawn_elements3++;
}

// layers painting over each other (depth writes off), or only depth (colour off, its solid parts: alpha over half)
void element3_draw_pass(const MaterialTextured3D* attributes, byte depth_only) {
    zox_gpu_set_depth_mask(depth_only);
    zox_gpu_set_color_mask(!depth_only);
    zox_gpu_float(attributes->alpha_cutoff, depth_only ? 0.5f : 0);
}

void element3_draw_end(const MaterialTextured3D* attributes) {
    zox_gpu_layered_end();
    zox_gpu_set_depth_mask(1);
    zox_gpu_set_color_mask(1);
    zox_gpu_float(attributes->alpha_cutoff, 0);
    zox_gpu_disable_blend();
    zox_gpu_disable_attribute(attributes->vertex_color);
    zox_gpu_disable_attribute(attributes->vertex_uv);
    zox_gpu_disable_attribute(attributes->vertex_position);
    zox_gpu_reset_texture();
    zox_gpu_reset_mesh();
    zox_disable_material();
}
