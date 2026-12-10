#include "types.c"

typedef struct {
    entity x, y;
} entity2;
typedef struct {
    entity x, y, z;
} entity3;
typedef struct {
    entity x, y, z, w;
} entity4;

#define zox_component_string_byte(c) " b [%i]", c->value
#define zox_component_string_byte2(c) " b2 [%ix%i]", c->value.x, c->value.y
#define zox_component_string_byte3(c) " b3 [%ix%ix%i]", c->value.x, c->value.y, c->value.z
#define zox_component_string_byte4(c) " b4 [%ix%ix%ix%i]", c->value.x, c->value.y, c->value.z, c->value.w
#define zox_component_string_sbyte(c) " sb [%i]", c->value
#define zox_component_string_sbyte2(c) " sb2 [%ix%i]", c->value.x, c->value.y
#define zox_component_string_sbyte3(c) " sb3 [%ix%ix%i]", c->value.x, c->value.y, c->value.z
#define zox_component_string_ushort(c) " u [%u]", c->value
#define zox_component_string_ushort2(c) " us2 [%ux%u]", (uint) c->value.x, (uint) c->value.y
#define zox_component_string_ushort3(c) " us3 [%ux%ux%u]", (uint) c->value.x, (uint) c->value.y, (uint) c->value.z
#define zox_component_string_int(c) " i [%i]", c->value
#define zox_component_string_int2(c) " i2 [%ix%i]", c->value.x, c->value.y
#define zox_component_string_int3(c) " i3 [%ix%ix%i]", c->value.x, c->value.y, c->value.z
#define zox_component_string_int4(c) " i4 [%ix%ix%ix%i]", c->value.x, c->value.y, c->value.z, c->value.w
#define zox_component_string_uint(c) " u [%u]", c->value
#define zox_component_string_uint2(c) " u2 [%ux%u]", c->value.x, c->value.y
#define zox_component_string_uint3(c) " u3 [%ux%ux%u]", c->value.x, c->value.y, c->value.z
#define zox_component_string_gint(c) " gi [%i]", c->value
#define zox_component_string_gint2(c) " gi2 [%ix%i]", c->value.x, c->value.y
#define zox_component_string_guint(c) " gu [%u]", c->value
#define zox_component_string_guint2(c) " gu2 [%ux%u]", c->value.x, c->value.y
#define zox_component_string_gchar(c) " gc [%i]", (int) c->value
#define zox_component_string_gsize(c) " gs [%lld]", (long long) c->value
#define zox_component_string_gsizei(c) " gsi [%i]", c->value
#define zox_component_string_lint(c) " li [%lld]", (long long) c->value
#define zox_component_string_ulong(c) " u [%llu]", (unsigned long long) c->value
#define zox_component_string_float(c) " f [%.2f]", c->value
#define zox_component_string_float2(c) " f2 [%.2fx%.2f]", c->value.x, c->value.y
#define zox_component_string_float3(c) " f3 [%.2fx%.2fx%.2f]", c->value.x, c->value.y, c->value.z
#define zox_component_string_float4(c) " f4 [%.1fx%.1fx%.1fx%.1f]", c->value.x, c->value.y, c->value.z, c->value.w
#define zox_component_string_float6(c) " f6 [%.2fx%.2fx%.2fx%.2fx%.2fx%.2f]", c->value.x, c->value.y, c->value.z, c->value.w, c->value.u, c->value.v
#define zox_component_string_float3x3(c) \
    " f3x3 [%.2f %.2f %.2f | %.2f %.2f %.2f | %.2f %.2f %.2f]", \
    c->value.x.x, c->value.x.y, c->value.x.z, \
    c->value.y.x, c->value.y.y, c->value.y.z, \
    c->value.z.x, c->value.z.y, c->value.z.z
#define zox_component_string_float4x4(c) \
    " f4x4 [%.2f %.2f %.2f %.2f | %.2f %.2f %.2f %.2f | %.2f %.2f %.2f %.2f | %.2f %.2f %.2f %.2f]", \
    c->value.x.x, c->value.x.y, c->value.x.z, c->value.x.w, \
    c->value.y.x, c->value.y.y, c->value.y.z, c->value.y.w, \
    c->value.z.x, c->value.z.y, c->value.z.z, c->value.z.w, \
    c->value.w.x, c->value.w.y, c->value.w.z, c->value.w.w
#define zox_component_string_double(c) " d [%.2lf]", c->value
#define zox_component_string_double2(c) " d2 [%.2lfx%.2lf]", c->value.x, c->value.y
#define zox_component_string_double3(c) " d3 [%.2lfx%.2lfx%.2lf]", c->value.x, c->value.y, c->value.z
#define zox_component_string_double4(c) " d4 [%.2lfx%.2lfx%.2lfx%.2lf]", c->value.x, c->value.y, c->value.z, c->value.w
#define zox_component_string_color(c) " c[%i.%i.%i.%i]", c->value.r, c->value.g, c->value.b, c->value.a
#define zox_component_string_color_rgb(c) " c[%i.%i.%i]", c->value.r, c->value.g, c->value.b
#define zox_component_string_entity(c) " e [%s]", zox_valid(c->value) ? zox_get_name(c->value) : "0"
#define zox_component_string_entity2(c) \
    " e [%s : %s]", \
    zox_valid(c->value.x) ? zox_get_name(c->value.x) : "0", \
    zox_valid(c->value.y) ? zox_get_name(c->value.y) : "0"
#define zox_component_string_entity3(c) \
    " e [%s : %s : %s]", \
    zox_valid(c->value.x) ? zox_get_name(c->value.x) : "0", \
    zox_valid(c->value.y) ? zox_get_name(c->value.y) : "0", \
    zox_valid(c->value.z) ? zox_get_name(c->value.z) : "0"
#define zox_component_string_entity4(c) \
    " e [%s : %s : %s : %s]", \
    zox_valid(c->value.x) ? zox_get_name(c->value.x) : "0", \
    zox_valid(c->value.y) ? zox_get_name(c->value.y) : "0", \
    zox_valid(c->value.z) ? zox_get_name(c->value.z) : "0", \
    zox_valid(c->value.w) ? zox_get_name(c->value.w) : "0"
#define zox_component_string_entities(c) " ee [%i]", c->value.length
#define zox_component_string_Ray(c) \
    " ray [%.2fx%.2fx%.2f -> %.2fx%.2fx%.2f]", \
    c->value.origin.x, c->value.origin.y, c->value.origin.z, \
    c->value.normal.x, c->value.normal.y, c->value.normal.z

zox_base_type(byte)
zox_base_type(byte2)
zox_base_type(byte3)
zox_base_type(byte4)
zox_base_type(sbyte)
zox_base_type(sbyte2)
zox_base_type(sbyte3)
zox_base_type(ushort)
zox_base_type(ushort2)
zox_base_type(ushort3)
zox_base_type(int)
zox_base_type(int2)
zox_base_type(int3)
zox_base_type(int4)
zox_base_type(uint)
zox_base_type(uint2)
zox_base_type(uint3)
zox_base_type(gint)
zox_base_type(gint2)
zox_base_type(guint)
zox_base_type(guint2)
zox_base_type(gchar)
zox_base_type(gsize)
zox_base_type(gsizei)
zox_base_type(lint)
zox_base_type(ulong)
zox_base_type(float)
zox_base_type(float2)
zox_base_type(float3)
zox_base_type(float4)
zox_base_type(float6)
zox_base_type(float3x3)
zox_base_type(float4x4)
zox_base_type(double)
zox_base_type(double2)
zox_base_type(double3)
zox_base_type(double4)
zox_base_type(color)
zox_base_type(color_rgb)
zox_base_type(entity)
zox_base_type(entity2)
zox_base_type(entity3)
zox_base_type(entity4)
zox_base_type(entities)
zox_base_type(Ray)

#define zox_component_string(type) zox_component_string##_##type(component##_##type)

zoxel_dynamic_array(byte)
zoxel_dynamic_array(int)
create_array_d_has(int)
zoxel_dynamic_array(int3)
zoxel_dynamic_array(float2)
zoxel_dynamic_array(float3)
zoxel_dynamic_array(float4)
zoxel_dynamic_array(float6)
zoxel_dynamic_array(float4x4)

void initialize_component_ids() {
    initialize_component_ids_byte();
    initialize_component_ids_byte2();
    initialize_component_ids_byte3();
    initialize_component_ids_byte4();
    initialize_component_ids_sbyte();
    initialize_component_ids_sbyte2();
    initialize_component_ids_sbyte3();
    initialize_component_ids_ushort();
    initialize_component_ids_ushort2();
    initialize_component_ids_ushort3();
    initialize_component_ids_int();
    initialize_component_ids_int2();
    initialize_component_ids_int3();
    initialize_component_ids_int4();
    initialize_component_ids_uint();
    initialize_component_ids_uint2();
    initialize_component_ids_uint3();
    initialize_component_ids_gint();
    initialize_component_ids_gint2();
    initialize_component_ids_guint();
    initialize_component_ids_guint2();
    initialize_component_ids_gchar();
    initialize_component_ids_gsize();
    initialize_component_ids_gsizei();
    initialize_component_ids_lint();
    initialize_component_ids_ulong();
    initialize_component_ids_float();
    initialize_component_ids_float2();
    initialize_component_ids_float3();
    initialize_component_ids_float4();
    initialize_component_ids_float6();
    initialize_component_ids_float3x3();
    initialize_component_ids_float4x4();
    initialize_component_ids_double();
    initialize_component_ids_double2();
    initialize_component_ids_double3();
    initialize_component_ids_double4();
    initialize_component_ids_color();
    initialize_component_ids_color_rgb();
    initialize_component_ids_entity();
    initialize_component_ids_entity2();
    initialize_component_ids_entity3();
    initialize_component_ids_entity4();
    initialize_component_ids_entities();
    initialize_component_ids_Ray();
}

void dispose_component_ids() {
    dispose_component_ids_byte();
    dispose_component_ids_byte2();
    dispose_component_ids_byte3();
    dispose_component_ids_byte4();
    dispose_component_ids_sbyte();
    dispose_component_ids_sbyte2();
    dispose_component_ids_sbyte3();
    dispose_component_ids_ushort();
    dispose_component_ids_ushort2();
    dispose_component_ids_ushort3();
    dispose_component_ids_int();
    dispose_component_ids_int2();
    dispose_component_ids_int3();
    dispose_component_ids_int4();
    dispose_component_ids_uint();
    dispose_component_ids_uint2();
    dispose_component_ids_uint3();
    dispose_component_ids_gint();
    dispose_component_ids_gint2();
    dispose_component_ids_guint();
    dispose_component_ids_guint2();
    dispose_component_ids_gchar();
    dispose_component_ids_gsize();
    dispose_component_ids_gsizei();
    dispose_component_ids_lint();
    dispose_component_ids_ulong();
    dispose_component_ids_float();
    dispose_component_ids_float2();
    dispose_component_ids_float3();
    dispose_component_ids_float4();
    dispose_component_ids_float6();
    dispose_component_ids_float3x3();
    dispose_component_ids_float4x4();
    dispose_component_ids_double();
    dispose_component_ids_double2();
    dispose_component_ids_double3();
    dispose_component_ids_double4();
    dispose_component_ids_color();
    dispose_component_ids_color_rgb();
    dispose_component_ids_entity();
    dispose_component_ids_entity2();
    dispose_component_ids_entity3();
    dispose_component_ids_entity4();
    dispose_component_ids_entities();
    dispose_component_ids_Ray();
}
