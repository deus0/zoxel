entity2 spawn_label3(
    ecs *world,
    const char* text,
    byte font_size,
    color fill,
    color outline,
    color font_fill,
    color font_outline,
    float scale,
    entity owner,
    float trail_offset,
    entity text_prefab)     // prefab_text3, or prefab_text3_mapped: one mesh from a glyph map
{
    entity2 output = { };
    byte2 padding = byte2_single(12);
    float3 spawn_position = float3_zero;
    size_t length = strlen(text);
    int2 canvas_size  = {
        length * font_size + padding.x * 2,
        font_size + padding.y * 2
    };
    entity e = spawn_canvas3(
        world,
        prefab_canvas3,
        spawn_position,
        scale,
        canvas_size);
    zox_set_unique_name(e, "label3");
    output.x = e;
    {
        entity panel = spawn_uic(
            world,
            prefab_frame3,
            e,
            float2_centre,
            int2_zero,
            canvas_size,
            canvas_size,
            fill,
            outline);
        {
            entity e2 = spawn_text(
                world,
                text_prefab,
                panel,
                int2_zero,
                float2_centre,
                font_size,
                zox_alignment_centre,
                padding,
                text,
                font_fill,
                font_outline);
            zox_setv(e2, LayoutSize, canvas_size);
            zox_setv(e2, Layer, 1);
            output.y = e2;
        }
    }
    if (owner) {
        zox_link(world, e, UIHolderLink, owner);
        zox_link(world, e, FollowTargetLink, owner);
        zox_set(e, UITrail, { (float3) { 0, trail_offset, 0 } });
    }
    return output;
}
