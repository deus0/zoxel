entity spawn_debug_text_sample(ecs* world, entity canvas) {
    const entity text = spawn_text(world, prefab_text, canvas, int2_zero, float2_half,
        32 * ui_scale, zox_alignment_centre, byte2_single(ui_scale), "Testing", style_fill(world, zox_id(Element)), style_outline(world, zox_id(Element)));
    zox_set_unique_name(text, "zox_tst_text");
    return text;
}
