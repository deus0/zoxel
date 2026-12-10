#pragma once

#define zox_id(name)\
    ecs_id(name)

#define zox_add_id(e, id) \
    ecs_add_id(world, e, id)

#define zoxd(T) ECS_COMPONENT_DEFINE(world, T)
#define zoxd_tag(T) ECS_TAG_DEFINE(world, T)

// NOTE: Can only be used on TAGS
// NOTE: Can only be used by TAGS that arn't used in system queries
#define zox_dont_fragment(T) \
     zox_add_id(zox_id(T), EcsDontFragment)

// NOTE: Avoid for system queries, use for zox_has checks
#define zoxd_nf_tag(T) \
    zoxd_tag(T); \
    zox_dont_fragment(T)

// A link to one target, linking again replaces the old target (Exclusive)
//  - use zox_link / zox_set_link / zox_get_link, avoid in system queries
#define zoxd_nf_link(T) \
    zoxd_tag(T); \
    zox_add_id(zox_id(T), EcsExclusive); \
    zox_dont_fragment(T)

// An Exclusive link, the linking entity is deleted when its target is (OnDeleteTarget, Delete)
//  - i.e. a 3D UI is deleted with the character it is held by
#define zoxd_nf_link_owned(T) \
    zoxd_tag(T); \
    zox_add_id(zox_id(T), EcsExclusive); \
    ecs_add_pair(world, zox_id(T), EcsOnDeleteTarget, EcsDelete); \
    zox_dont_fragment(T)

// A link to many targets, iterate with zox_each_link, count with zox_get_links_count
//  - targets are not kept in insertion order
#define zoxd_nf_links(T) \
    zoxd_nf_tag(T)

// so we can change fragmentation rules here
#define zoxd_tag_event(T) \
    zoxd_tag(T)

#ifdef flecs_profiler
#define zoxd_reflect_1(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "value", .type = zox_id(Type) } \
        } \
    })

#define zoxd_reflect_2(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "x", .type = zox_id(Type) }, \
            { .name = "y", .type = zox_id(Type) } \
        } \
    })

#define zoxd_reflect_3(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "x", .type = zox_id(Type) }, \
            { .name = "y", .type = zox_id(Type) }, \
            { .name = "z", .type = zox_id(Type) } \
        } \
    })

#define zoxd_reflect_4(T, Type) \
    ecs_struct(world, { \
        .entity = zox_id(T), \
        .members = { \
            { .name = "x", .type = zox_id(Type) }, \
            { .name = "y", .type = zox_id(Type) }, \
            { .name = "z", .type = zox_id(Type) }, \
            { .name = "w", .type = zox_id(Type) } \
        } \
    })
#else
#define zoxd_reflect_1(T, Type)
#define zoxd_reflect_2(T, Type)
#define zoxd_reflect_3(T, Type)
#define zoxd_reflect_4(T, Type)
#endif
#define zoxd_reflect_0(T, Type)

#define zoxd_base(T, type, primitive, dimensions) \
    extern entity_array_d* component_ids_##type; \
    zoxd(T); \
    entity_array_d_add(component_ids_##type, ecs_id(T)); \
    zoxd_reflect_##dimensions(T, primitive)

#define zoxd_base_dest(T, type, primitive, dimensions) \
    extern entity_array_d* component_ids_##type; \
    zoxd_dest(T) \
    entity_array_d_add(component_ids_##type, ecs_id(T)); \
    zoxd_reflect_##dimensions(T, primitive)

#define zoxd_base_dest_old(T, type, primitive, dimensions) \
    extern entity_array_d* component_ids_##type; \
    zoxd_dest_old(T) \
    entity_array_d_add(component_ids_##type, ecs_id(T)); \
    zoxd_reflect_##dimensions(T, primitive)

#define zoxd_byte(T) zoxd_base(T, byte, ecs_u8_t, 1)
#define zoxd_byte2(T) zoxd_base(T, byte2, ecs_u8_t, 2)
#define zoxd_byte3(T) zoxd_base(T, byte3, ecs_u8_t, 3)
#define zoxd_byte4(T) zoxd_base(T, byte4, ecs_u8_t, 4)
#define zoxd_sbyte(T) zoxd_base(T, sbyte, ecs_i8_t, 1)
#define zoxd_sbyte2(T) zoxd_base(T, sbyte2, ecs_i8_t, 2)
#define zoxd_sbyte3(T) zoxd_base(T, sbyte3, ecs_i8_t, 3)
#define zoxd_ushort(T) zoxd_base(T, ushort, ecs_u16_t, 1)
#define zoxd_ushort2(T) zoxd_base(T, ushort2, ecs_u16_t, 2)
#define zoxd_ushort3(T) zoxd_base(T, ushort3, ecs_u16_t, 3)
#define zoxd_int(T) zoxd_base(T, int, ecs_i32_t, 1)
#define zoxd_int2(T) zoxd_base(T, int2, ecs_i32_t, 2)
#define zoxd_int3(T) zoxd_base(T, int3, ecs_i32_t, 3)
#define zoxd_int4(T) zoxd_base(T, int4, ecs_i32_t, 4)
#define zoxd_uint(T) zoxd_base(T, uint, ecs_u32_t, 1)
#define zoxd_uint2(T) zoxd_base(T, uint2, ecs_u32_t, 2)
#define zoxd_uint3(T) zoxd_base(T, uint3, ecs_u32_t, 3)
#define zoxd_gint(T) zoxd_base(T, gint, ecs_i32_t, 1)
#define zoxd_gint2(T) zoxd_base(T, gint2, ecs_i32_t, 2)
#define zoxd_guint(T) zoxd_base(T, guint, ecs_u32_t, 1)
#define zoxd_guint2(T) zoxd_base(T, guint2, ecs_u32_t, 2)
#define zoxd_gchar(T) zoxd_base(T, gchar, ecs_i8_t, 1)
#define zoxd_gsize(T) zoxd_base(T, gsize, ecs_iptr_t, 1)
#define zoxd_gsizei(T) zoxd_base(T, gsizei, ecs_i32_t, 1)
#define zoxd_lint(T) zoxd_base(T, lint, ecs_i64_t, 1)
#define zoxd_ulong(T) zoxd_base(T, ulong, ecs_u64_t, 1)
#define zoxd_float(T) zoxd_base(T, float, ecs_f32_t, 1)
#define zoxd_float2(T) zoxd_base(T, float2, ecs_f32_t, 2)
#define zoxd_float3(T) zoxd_base(T, float3, ecs_f32_t, 3)
#define zoxd_float4(T) zoxd_base(T, float4, ecs_f32_t, 4)
#define zoxd_float6(T) zoxd_base(T, float6, ecs_f32_t, 0)
#define zoxd_float3x3(T) zoxd_base(T, float3x3, ecs_f32_t, 0)
#define zoxd_float4x4(T) zoxd_base(T, float4x4, ecs_f32_t, 0)
#define zoxd_double(T) zoxd_base(T, double, ecs_f64_t, 1)
#define zoxd_double2(T) zoxd_base(T, double2, ecs_f64_t, 2)
#define zoxd_double3(T) zoxd_base(T, double3, ecs_f64_t, 3)
#define zoxd_double4(T) zoxd_base(T, double4, ecs_f64_t, 4)
#define zoxd_color(T) zoxd_base(T, color, ecs_u8_t, 4)
#define zoxd_color_rgb(T) zoxd_base(T, color_rgb, ecs_u8_t, 3)
#define zoxd_entity(T) zoxd_base(T, entity, ecs_entity_t, 1)
#define zoxd_entity2(T) zoxd_base(T, entity2, ecs_entity_t, 2)
#define zoxd_entity3(T) zoxd_base(T, entity3, ecs_entity_t, 3)
#define zoxd_entity4(T) zoxd_base(T, entity4, ecs_entity_t, 4)
#define zoxd_Ray(T) zoxd_base(T, Ray, ecs_f32_t, 0)

#define zoxd_uint_dest(T) zoxd_base_dest_old(T, uint, ecs_u32_t, 0)
#define zoxd_uint2_dest(T) zoxd_base_dest_old(T, uint2, ecs_u32_t, 0)
#define zoxd_ushort_dest(T) zoxd_base_dest_old(T, ushort, ecs_u16_t, 0)
#define zoxd_gint_dest(T) zoxd_base_dest_old(T, gint, ecs_i32_t, 1)
#define zoxd_guint_dest(T) zoxd_base_dest(T, guint, ecs_u32_t, 1)
#define zoxd_guint_dest_old(T) zoxd_base_dest_old(T, guint, ecs_u32_t, 0)
#define zoxd_guint2_dest(T) zoxd_base_dest(T, guint2, ecs_u32_t, 2)
#define zoxd_guint2_dest_old(T) zoxd_base_dest_old(T, guint2, ecs_u32_t, 0)
