typedef unsigned char byte;
typedef unsigned short ushort;
typedef unsigned int uint;
//  reflected as u64 over 4 bytes)
typedef uint64_t ulong;         // 64 bits everywhere (unsigned long is 32 on windows: gl fences cut, ulong components
typedef int64_t lint;           // 64 bits everywhere too (seeds: long is 32 on windows, its worlds weren't linux's)
typedef signed char sbyte;
#ifndef bool
    typedef unsigned char bool;
    #define true 1
    #define false 0
#endif
typedef void (*event_pointer)(void*);
// Flecs
typedef ecs_entity_t entity;
typedef ecs_iter_t iter;

#include "dynamic_array.c"
#include "enums.c"

// Graphics
#ifdef zox_sdl
    typedef GLint gint;
    typedef GLuint guint;
    typedef GLchar gchar;
    typedef GLsizeiptr gsize;   // buffer sizes
    typedef GLsizei gsizei;   // regular sizes
#else
    typedef int gint;
    typedef uint guint;
    typedef char gchar;
    typedef uint gsize;
    typedef uint gsizei;
#endif

typedef struct {
    gint x, y;
} gint2;

typedef struct {
    guint x, y;
} guint2;

typedef struct {
    entity x, y;
} entity2;

typedef struct {
    entity x, y, z;
} entity3;

typedef struct {
    entity x, y, z, w;
} entity4;

typedef struct {
    int length;
    byte* value;
} text;

typedef struct {
    float x, y;
} float2;

typedef struct {
    float x, y, z;
} float3;

typedef struct {
    float x, y, z, w;
} float4;

typedef struct {
    float x, y, z, w, u, v;
} float6;

typedef struct {
    float4 x, y, z, w;
} float4x4;

typedef struct {
    sbyte x, y;
} sbyte2;

typedef struct {
    sbyte x, y, z;
} sbyte3;

typedef struct {
    ushort x, y;
} ushort2;

typedef struct {
    ushort x, y, z;
} ushort3;

typedef struct {
    byte x, y;
} byte2;

typedef struct {
    byte x, y, z;
} byte3;

typedef struct {
    byte x, y, z, w;
} byte4;

typedef struct {
    int x, y;
} int2;

typedef struct {
    int x, y, z;
} int3;

typedef struct {
    int x, y, z, w;
} int4;

typedef struct {
    unsigned int x, y;
} uint2;

typedef struct {
    unsigned int x, y, z;
} uint3;

typedef struct {
    float3 x, y, z;
} float3x3;

typedef struct {
    double x, y;
} double2;

typedef struct {
    double x, y, z;
} double3;

typedef struct {
    double x, y, z, w;
} double4;

typedef struct {
    byte r, g, b, a;
} color;

typedef struct {
    byte r, g, b;
} color_rgb;

static const guint2 guint2_zero = { 0, 0 };

typedef struct {
    float3 origin;
    float3 normal;
} Ray;

typedef struct {
    float3 normal;
    float distance;
} plane;

typedef struct {
    float3 center, extents;
} bounds;
