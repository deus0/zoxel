// Uses a model node to fill with shape data

void process_node_model_generate_colors(
    ecs* world,
    entity node,
    entity vox,
    lint seed,
    color node_color,
    byte count)
{
    if (!zox_valid(vox) || !zox_valid(node)) {
        return;
    }
    if (!zox_has(vox, ColorRGBs)) {
        zox_loge("[process_node_model_generate_colors] Vox [%s] has invalid components.", zox_get_name(vox));
        return;
    }
    color_rgb vcolor_rgb = color_to_color_rgb(node_color);
    ColorRGBs* colors = zox_getm(vox, ColorRGBs);
    // the complement of the model's first colour (its base): the hue turned round, a seeded nudge to it, and its
    //  brightness the other way, so it always stands out (a cookie's chips on its dough), alien but readable
    if (zox_has(node, HueComplement) && colors->length) {
        const float3 base = color_rgb_to_hsv(colors->value[0]);
        const uint s = (uint) seed * 2246822519u + 3266489917u;
        const float hue = zox_fmod(base.x + 180 + seed_rangef(s, -30, 30) + 360, 360);
        const float saturation = seed_rangef(s + 1, 45, 90);
        const float value = base.z > 50 ? seed_rangef(s + 2, 18, 38) : seed_rangef(s + 2, 70, 92);
        vcolor_rgb = color_to_color_rgb(hsv_to_color((float3) { hue, saturation, value }));
    }
    float2 crange = (float2) {
        1 - default_color_range,
        1 + default_color_range
    };
    // TODO: Reset colors at start of blueprint running
    // resize_ColorRGBs(colors, 0);
    for (byte i = 0; i < count; i++) {
        // shades from the seed, the same model the same colours (was zox_rand(), every run different)
        float m = seed_rangef((uint) seed + i * 7919u + 17u, crange.x, crange.y);
        color_rgb ucolor = vcolor_rgb;
        color_rgb_multiply_float(&ucolor, m);
        add_to_ColorRGBs(colors, ucolor);
    }
}

// a colors node: NodeColors shades of a colour (its own Color, a seeded one in its ColorHSV range, or any seeded one)
void model_colors_step(ecs* world, ModelRun* run, entity node, entity vox) {
    const ushort inner_seed_shift = 39393;
    if (!zox_has(node, NodeColors)) {
        zox_loge("Node (colors) [%s] has invalid components.", zox_getn(node));
        return;
    }
    if (!run->seed) {
        run->seed = zox_has(vox, Seed) ? zox_getv(vox, Seed) : 0;
    }
    color node_color;
    if (zox_has(node, Color)) {
        node_color = zox_getv(node, Color);
    } else if (zox_has(node, ColorHSV)) {
        const float6 r = zox_getv(node, ColorHSV);
        const uint s = seed_rand((uint) run->seed + inner_seed_shift);
        run->seed = s;
        node_color = hsv_to_color((float3) { zox_fmod(seed_rangef(s, r.x, r.y) + 360, 360),
            seed_rangef(s + 1, r.z, r.w), seed_rangef(s + 2, r.u, r.v) });
    } else {
        node_color = seed_color(&run->seed, inner_seed_shift);
    }
    process_node_model_generate_colors(world, node, vox, run->seed, node_color, zox_getv(node, NodeColors));
}
