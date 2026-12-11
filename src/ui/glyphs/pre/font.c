entity spawn_font_prefab(ecs *world) {
    zox_prefab();
    zox_prefab_name("font");
    zox_add(e, Font);
    zox_add(e, FontData);
    return e;
}

void set_font(ecs* world, entity e, const byte2* points, byte length) {
    FontData data = { 0 };
    initialize_FontData(&data, length);
    memcpy(data.value, points, length * sizeof(byte2));
    zox_set_ptr(e, FontData, data);
    dispose_FontData(&data);
}

void set_font_direct(ecs* world, entity e, byte2* points, byte length) {
    FontData* data = zox_getm(e, FontData);
    dispose_FontData(data);
    data->length = length;
    data->value = points;
}

entity spawn_font(
    ecs* world,
    entity parent,
    entity prefab,
    const byte2 *points,
    byte length)
{
    if (!points ||
        length == 0)
    {
        zox_log("! [spawn_font] cannot spawn null points\n")
        return 0;
    }
    zox_instance(prefab);
    zox_name("font");
    zox_set_parent(world, e, parent);
    set_font(world, e, points, length);
    return e;
}

// doesn't clone points
entity spawn_font_direct(
    ecs *world,
    entity prefab,
    byte2 *points,
    byte length)
{
    zox_instance(prefab);
    zox_name("font");
    set_font_direct(world, e, points, length);
    return e;
}
