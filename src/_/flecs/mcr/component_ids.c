#pragma once
#include <flecs.h>
#include "component_registration.c"
#include "../../dat/component_types.c"

typedef ecs_world_t ecs;

#define zox_id_linkage
#define zox_tag_extern(T) extern ECS_DECLARE(T)
#define zoxc_id_extern(T) extern ECS_COMPONENT_DECLARE(T)
#ifdef zox_scan_components
    #define zox_tag(T) zox_header_tag(T)
    #define zoxc_custom(T) zox_header_component(T)
    #define zoxc(T, type) zox_header_value(T, type)
#else
    #define zox_tag(T) zox_id_linkage ECS_DECLARE(T)
    #define zoxc_custom(T) zox_id_linkage ECS_COMPONENT_DECLARE(T)
    #define zoxc(T, type) zox_component_type(T, type); zoxc_custom(T)
#endif

#define zox_component_type(T, type) typedef struct { type value; } T
#define zoxc_extern(T, type) zox_component_type(T, type); extern ECS_COMPONENT_DECLARE(T)

#define zoxc_byte(T) zoxc(T, byte)
#define zoxc_byte2(T) zoxc(T, byte2)
#define zoxc_byte3(T) zoxc(T, byte3)
#define zoxc_byte4(T) zoxc(T, byte4)
#define zoxc_sbyte(T) zoxc(T, sbyte)
#define zoxc_sbyte2(T) zoxc(T, sbyte2)
#define zoxc_sbyte3(T) zoxc(T, sbyte3)
#define zoxc_ushort(T) zoxc(T, ushort)
#define zoxc_ushort2(T) zoxc(T, ushort2)
#define zoxc_ushort3(T) zoxc(T, ushort3)
#define zoxc_int(T) zoxc(T, int)
#define zoxc_int2(T) zoxc(T, int2)
#define zoxc_int3(T) zoxc(T, int3)
#define zoxc_int4(T) zoxc(T, int4)
#define zoxc_uint(T) zoxc(T, uint)
#define zoxc_uint2(T) zoxc(T, uint2)
#define zoxc_uint3(T) zoxc(T, uint3)
#define zoxc_gint(T) zoxc(T, gint)
#define zoxc_gint2(T) zoxc(T, gint2)
#define zoxc_guint(T) zoxc_dest(T, guint)
#define zoxc_guint2(T) zoxc(T, guint2)
#define zoxc_gchar(T) zoxc(T, gchar)
#define zoxc_gsize(T) zoxc(T, gsize)
#define zoxc_gsizei(T) zoxc(T, gsizei)
#define zoxc_lint(T) zoxc(T, lint)
#define zoxc_ulong(T) zoxc(T, ulong)
#define zoxc_float(T) zoxc(T, float)
#define zoxc_float2(T) zoxc(T, float2)
#define zoxc_float3(T) zoxc(T, float3)
#define zoxc_float4(T) zoxc(T, float4)
#define zoxc_float6(T) zoxc(T, float6)
#define zoxc_float3x3(T) zoxc(T, float3x3)
#define zoxc_float4x4(T) zoxc(T, float4x4)
#define zoxc_double(T) zoxc(T, double)
#define zoxc_double2(T) zoxc(T, double2)
#define zoxc_double3(T) zoxc(T, double3)
#define zoxc_double4(T) zoxc(T, double4)
#define zoxc_color(T) zoxc(T, color)
#define zoxc_color_rgb(T) zoxc(T, color_rgb)
#define zoxc_entity(T) zoxc(T, entity)
#define zoxc_entity2(T) zoxc(T, entity2)
#define zoxc_entity3(T) zoxc(T, entity3)
#define zoxc_entity4(T) zoxc(T, entity4)
#define zoxc_Ray(T) zoxc(T, Ray)
