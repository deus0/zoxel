// 3D uis, a canvas at a time: its elements in layer order, painting over each other, depth tested against the world and
//  the canvases drawn before; then its depth written (its solid parts), so later canvases go behind it
//  - canvases aren't sorted (thousands), only each one's elements (under 100): doc/modules/uis.md (the translucency gotcha)
//  - its elements come in tree order (a parent before its children), nearly layer order already: an insertion sort
//  - a hidden element (Invisible) hides its children too, i.e. a scrolled list's rows (texts set their own
//      Invisible when respawned)
//  - so does one shrunk away (LocalScale1 0: AutoHide, ui_shrink): meshes are baked at their layout size, scale
//      unread, a full stat's hidden bar drew whole over its wrist pane's closed gap (Quest)
//  - the player's own (its menus, their tooltips, the actionbar, loading: a canvas3 under its 2D canvas) draw over the
//      world, never hidden by it; those placed in it (name labels, speech, popups) hide behind walls: xr's eye render
//      draws them apart (canvas3_pass), the world's, then the depth cleared, then the player's (Quest: the home's
//      window drawn over the pause menu, its walls 0.7m away, the menu 1.2m)
byte canvas3_pass = 0;      // the canvases drawn: 0 all, 1 those in the world, 2 the player's

// the player's own: a child of its 2D canvas (spawn_window, huds3_spawn_root)
static inline byte canvas3_over_world(ecs* world, entity e) {
    const entity parent = zox_get_parent(world, e);
    return zox_valid(parent) && zox_has(parent, Canvas) && !zox_has(parent, Canvas3);
}

// its fade by the camera drawing it (DistanceFade: whole to x metres, gone at y), 1 without one: per camera, an eye's
//  or a split screen's own, no state kept; and its own fade as it leaves (Alpha: fadeout_system)
static inline float canvas3_alpha(ecs* world, entity e) {
    const float own = zox_has(e, Alpha) ? zox_getv(e, Alpha) : 1;
    if (!zox_has(e, DistanceFade) || !zox_valid(renderer_camera) || !zox_has(renderer_camera, Position3D)) {
        return own;
    }
    const float2 fade = zox_getv(e, DistanceFade);
    const float distance = float3_distance(zox_getv(e, Position3D), zox_getv(renderer_camera, Position3D));
    return own * clampf(1 - (distance - fade.x) / float_max(fade.y - fade.x, 0.001f), 0, 1);
}

// could it be in view (planes: the view's, planes_from_view_projection): a sphere round it, its canvas's half diagonal
//  doubled and a margin (its elements can sit past its edges, a tooltip beside its window); those behind the view
//  aren't gathered or drawn (an XR eye drew every name label and health bar round it, a Quest's frame time)
#define canvas3_cull_margin 0.5f
static inline byte canvas3_in_view(ecs* world, entity e, const plane* planes) {
    const int2 size = zox_getv(e, LayoutSize);
    const float3 scale = zox_has(e, Scale3) ? zox_getv(e, Scale3) : float3_single(zox_getv(e, Scale1));
    const float width = size.y ? scale.x * size.x / size.y : scale.x;
    const float radius = sqrtf(width * width + scale.y * scale.y) + canvas3_cull_margin;
    return is_sphere_in_frustum(planes, float4x4_get_position(zox_getv(e, TransformMatrix)), radius);
}

// its shown elements under e, in tree order, appended to elements
static inline void canvas3_gather(ecs* world, entity e, entity_array_d* elements) {
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e2 = it.entities[i];
            const byte shrunk = zox_has(e2, LocalScale1) && zox_getv(e2, LocalScale1) <= 0;
            if (shrunk || (zox_has(e2, Invisible))) {
                continue;
            }
            if (zox_has(e2, Element3) && zox_has(e2, Layer)) {
                entity_array_d_add(elements, e2);
            }
            canvas3_gather(world, e2, elements);
        }
    }
}

void canvas3_render_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    const MaterialTextured3D* attributes = NULL;
    entity_array_d* elements = create_entity_array_d(initial_dynamic_array_size);
    element3_drawn* drawn = NULL;
    size_t drawn_capacity = 0;
    plane planes[6];
    planes_from_view_projection(render_view_cull(), planes);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if ((canvas3_pass && canvas3_over_world(world, e) != (canvas3_pass == 2))) {
            continue;
        }
        if (!canvas3_in_view(world, e, planes)) {
            continue;
        }
        const float alpha = canvas3_alpha(world, e);
        if (alpha <= 0) {
            continue;
        }
        elements->size = 0;
        canvas3_gather(world, e, elements);
        const int count = elements->size;
        if (!count) {
            continue;
        }
        for (int a = 1; a < count; a++) {
            const entity element = elements->data[a];
            const byte layer = zox_getv(element, Layer);
            int b = a;
            while (b > 0 && zox_getv(elements->data[b - 1], Layer) > layer) {
                elements->data[b] = elements->data[b - 1];
                b--;
            }
            elements->data[b] = element;
        }
        if (!attributes) {
            attributes = element3_draw_begin(world);
            if (!attributes) {
                dispose_entity_array_d(elements);
                zox_free(drawn);
                return;
            }
        }
        if ((size_t) count > drawn_capacity) {
            drawn = zox_realloc(drawn, count * sizeof(element3_drawn));
            drawn_capacity = count;
        }
        float4x4 turn_matrix;
        const float4x4* turn = element3_billboard_turn(world, e, &turn_matrix) ? &turn_matrix : NULL;
        element3_alpha = alpha;
        zox_gpu_float(attributes->alpha, alpha);
        int shown = 0;
        for (int a = 0; a < count; a++) {
            shown += element3_prepare(world, elements->data[a], turn, &drawn[shown]);
        }
        element3_draw_pass(attributes, 0);
        for (int a = 0; a < shown; a++) {
            element3_draw(attributes, &drawn[a], 0);
        }
        element3_draw_pass(attributes, 1);
        for (int a = 0; a < shown; a++) {
            element3_draw(attributes, &drawn[a], 1);
        }
    }
    if (attributes) {
        element3_draw_end(attributes);
    }
    dispose_entity_array_d(elements);
    zox_free(drawn);
    zox_sys_on_end();
} zoxd_system(canvas3_render_system);
