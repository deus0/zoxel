typedef struct {
    byte code;
    byte lane;
    size_t size;
} save_component_format;

enum { save_component_legacy_last = 9, save_component_string = 64 };

// The numeric codes are part of the journal format.
static save_component_format save_component_schema(ecs* world, entity component) {
    if (component != zox_id_component(component) ||
        !zox_alive(component) || !zox_has(component, Saved)) return (save_component_format) { 0 };
#define save_base(T, code, lane, count) \
    if (is_component_type_##T(component) && zox_component_size(world, component) == (lane) * (count)) \
        return (save_component_format) { code, lane, (lane) * (count) }
    save_base(byte, 1, 1, 1);
    save_base(sbyte, 2, 1, 1);
    save_base(ushort, 3, 2, 1);
    save_base(int, 4, 4, 1);
    save_base(uint, 5, 4, 1);
    save_base(lint, 6, 8, 1);
    save_base(ulong, 7, 8, 1);
    save_base(float, 8, 4, 1);
    save_base(double, 9, 8, 1);
    save_base(byte2, 10, 1, 2);
    save_base(byte3, 11, 1, 3);
    save_base(byte4, 12, 1, 4);
    save_base(sbyte2, 13, 1, 2);
    save_base(sbyte3, 14, 1, 3);
    save_base(ushort2, 15, 2, 2);
    save_base(ushort3, 16, 2, 3);
    save_base(int2, 17, 4, 2);
    save_base(int3, 18, 4, 3);
    save_base(int4, 19, 4, 4);
    save_base(uint2, 20, 4, 2);
    save_base(uint3, 21, 4, 3);
    save_base(float2, 22, 4, 2);
    save_base(float3, 23, 4, 3);
    save_base(float4, 24, 4, 4);
    save_base(float6, 25, 4, 6);
    save_base(float3x3, 26, 4, 9);
    save_base(float4x4, 27, 4, 16);
    save_base(double2, 28, 8, 2);
    save_base(double3, 29, 8, 3);
    save_base(double4, 30, 8, 4);
    save_base(color, 31, 1, 4);
    save_base(color_rgb, 32, 1, 3);
#undef save_base
    if (zox_has(component, FixedString)) {
        return (save_component_format) { save_component_string, 1, zox_component_size(world, component) };
    }
    return (save_component_format) { 0 };
}

static size_t saved_component_size(ecs* world, entity component) {
    return save_component_schema(world, component).size;
}

// Copies a marked component's native bytes to a caller-owned buffer. Zero means no bytes written.
size_t save_component(ecs* world, entity target, entity component, byte* buffer, size_t capacity) {
    const size_t size = saved_component_size(world, component);
    if (!size || size > capacity || !buffer || !zox_alive(target)) return 0;
    const void* value = zox_get_id(target, component);
    if (!value) return 0;
    if (component == zox_id(ID) && !((const ID*) value)->value) return 0;
    memcpy(buffer, value, size);
    return size;
}

// Applies exactly one marked component. Invalid inputs leave the destination untouched.
byte load_component(ecs* world, entity target, entity component, const byte* buffer, size_t length) {
    const size_t size = saved_component_size(world, component);
    if (!size || size != length || !buffer || !zox_alive(target)) return 0;
    if (component == zox_id(ID)) {
        ID identity;
        memcpy(&identity, buffer, sizeof(identity));
        return restore_entity_id(world, target, identity.value);
    }
    // Flecs hooks can read the incoming value through a typed pointer.
    byte local[64] __attribute__((aligned));
    byte* value = size <= sizeof(local) ? local : malloc(size);
    if (!value) return 0;
    memcpy(value, buffer, size);
    zox_set_id_bytes(target, component, size, value);
    if (value != local) free(value);
    return 1;
}
