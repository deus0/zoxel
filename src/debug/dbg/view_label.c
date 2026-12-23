// what the tools' cameras look at, each its own copy of a model (CameraFilter)
const float3 dbg_view_spot = { 0, 0, 0 };
const float dbg_view_fov = 50;

// a label on a dark panel, over the views (layer 10)
entity spawn_view_label(ecs* world, entity canvas, int2 at, const char* text, byte font_size, byte alignment) {
    return spawn_label(world, prefab_label2t, canvas, at, float2_zero, byte2_single(3 * ui_scale), text, font_size,
        alignment, 10, (color) { 24, 24, 28, 230 }, (color) { 70, 70, 80, 255 }, color_white, (color) { 0, 0, 0, 255 });
}
