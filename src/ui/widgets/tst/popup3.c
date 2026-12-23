// tst: popup3, a popup text in the world (ins/popup3.c): its text is its own, it rises over its spawn point, never
//  under it or sideways, and it's gone after its lifetime
static byte zox_tst_popup3_ready(ecs* world) {
    static entity popup;
    static float highest;
    const float3 from = { 1, 2, 3 };
    if (!popup) {
        popup = spawn_popup3_easy(world, "12", color_red, from, 1, 0.5f);
        const entity text = zox_get_child_by_id(world, popup, zox_id(Text));
        const TextData* data = zox_valid(text) ? zox_get(text, TextData) : NULL;
        zox_tst_check(data && data->length == 2, "the popup's text isn't 2 letters");
        highest = from.y;
        return 0;
    }
    zox_tst_waiting = "its lifetime to end";
    if (zox_valid(popup)) {
        const float3 at = zox_getv(popup, Position3D);
        if (at.x != from.x || at.z != from.z || at.y < from.y) {
            zox_tst_check(0, "the popup left its line, at [%f %f %f]", at.x, at.y, at.z);
            return 1;
        }
        highest = float_max(highest, at.y);
        return 0;
    }
    zox_tst_check(highest > from.y, "the popup never rose");
    return 1;
}
