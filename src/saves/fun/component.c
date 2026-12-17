static size_t saved_component_size(ecs* world, entity component) {
    if (component != zox_id_component(component) ||
        !zox_alive(component) || !zox_has(component, Saved)) return 0;
    if (is_component_type_byte(component) || is_component_type_sbyte(component) ||
        is_component_type_ushort(component) ||
        is_component_type_int(component) || is_component_type_uint(component) ||
        is_component_type_lint(component) || is_component_type_ulong(component) ||
        is_component_type_float(component) || is_component_type_double(component)) {
        return zox_component_size(world, component);
    }
    return 0;
}

// Copies a marked scalar's native bytes to a caller-owned buffer. Zero means no bytes written.
size_t save_component(ecs* world, entity target, entity component, byte* buffer, size_t capacity) {
    const size_t size = saved_component_size(world, component);
    if (!size || size > capacity || !buffer || !zox_alive(target)) return 0;
    const void* value = zox_get_id(target, component);
    if (!value) return 0;
    if (component == zox_id(ID) && !((const ID*) value)->value) return 0;
    memcpy(buffer, value, size);
    return size;
}

// Applies exactly one marked scalar. Invalid inputs leave the destination untouched.
byte load_component(ecs* world, entity target, entity component, const byte* buffer, size_t length) {
    const size_t size = saved_component_size(world, component);
    if (!size || size != length || !buffer || !zox_alive(target)) return 0;
    if (component == zox_id(ID)) {
        ID identity;
        memcpy(&identity, buffer, sizeof(identity));
        return restore_entity_id(world, target, identity.value);
    }
    // Flecs hooks can read the incoming scalar through a typed pointer.
    byte value[size] __attribute__((aligned));
    memcpy(value, buffer, size);
    zox_set_id_bytes(target, component, size, value);
    return 1;
}
