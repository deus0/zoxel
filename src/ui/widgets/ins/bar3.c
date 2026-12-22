// a bar on a canvas3 of its own (spawn_bar), over its owner if it has one
//  - returns the canvas, the bar and its text
entity3 spawn_bar3(
    ecs *world,
    float3 position,
    float scale,
    int2 size,
    byte font_size,
    color fill,
    color outline,
    color fill2,
    color outline2,
    color font_fill,
    color font_outline,
    entity owner,
    float trail_offset)
{
    const entity e = spawn_canvas3(world, prefab_canvas3, position, scale, size);
    zox_set_unique_name(e, "bar3");
    const entity3 bar = spawn_bar(world, prefab_bar2, e, int2_zero, size, float2_centre, font_size, byte2_single(6),
        fill, outline, fill2, outline2, font_fill, font_outline, "Health");
    zox_setv(bar.y, LayoutSize, size);
    // drawn at half the width, stretched to its level: its outline twice as thick at the sides
    zox_setv(bar.z, TextureSize, ((int2) { size.x / 2, size.y }));
    canvas3_follow(world, e, owner, trail_offset);
    return (entity3) { e, bar.x, bar.y };
}
