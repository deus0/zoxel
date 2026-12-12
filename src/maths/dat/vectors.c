// Vector and matrix constants, and clampf
static const int2 int2_zero   = { 0, 0 };
static const int2 int2_one    = { 1, 1 };
static const int2 int2_two    = { 2, 2 };
static const int2 int2_four   = { 4, 4 };
static const int2 int2_hidden = { -666, -666 };

static const int3 int3_zero     = { 0, 0, 0 };
static const int3 int3_one      = { 1, 1, 1 };
static const int3 int3_chaos    = { -666, -666, -666 };
static const int3 int3_left     = { -1, 0, 0 };
static const int3 int3_right    = {  1, 0, 0 };
static const int3 int3_down     = {  0, -1, 0 };
static const int3 int3_up       = {  0, 1, 0 };
static const int3 int3_backward = {  0, 0, -1 };
static const int3 int3_forward  = {  0, 0, 1 };

static const int2 int2_left_     = { -1, 0 };
static const int2 int2_right_    = {  1, 0 };
static const int2 int2_backward_ = {  0, -1 };
static const int2 int2_forward_  = {  0, 1 };

static const int4 int4_zero = { 0, 0, 0, 0 };

static const byte2 byte2_zero = { 0, 0 };

static const byte3 byte3_zero = { 0, 0, 0 };
static const byte3 byte3_full = { 255, 255, 255 };

static inline float clampf(const float v, const float lo, const float hi) {
    return v < lo ? lo
    : v > hi ? hi
    : v;
}

static const float2 float2_zero      = { 0.0f, 0.0f };
static const float2 float2_half      = { 0.5f, 0.5f };
static const float2 float2_one       = { 1.0f, 1.0f };
static const float2 float2_centre           = { 0.5f, 0.5f };
static const float2 float2_top              = { 0.5f, 1 };
static const float2 float2_bottom           = { 0.5f, 0 };
static const float2 float2_left             = { 0, 0.5f };
static const float2 float2_right            = { 1, 0.5f };
static const float2 float2_bottom_left      = { 0, 0 };
static const float2 float2_bottom_right     = { 1, 0 };
static const float2 float2_top_left         = { 0, 1 };
static const float2 float2_top_right        = { 1, 1 };

static const float3 float3_zero     = { 0.0f, 0.0f, 0.0f };
static const float3 float3_one      = { 1.0f, 1.0f, 1.0f };
static const float3 float3_halff    = { 0.5f, 0.5f, 0.5f };
static const float3 float3_left     = { -1.0f, 0.0f, 0.0f };
static const float3 float3_right    = { 1.0f, 0.0f, 0.0f };
static const float3 float3_down     = { 0.0f, -1.0f, 0.0f };
static const float3 float3_up       = { 0.0f, 1.0f, 0.0f };
static const float3 float3_backward = { 0.0f, 0.0f, -1.0f };
static const float3 float3_forward  = { 0.0f, 0.0f, 1.0f };

static const float4 float4_zero     = { 0.0f, 0.0f, 0.0f, 0.0f };
static const float4 float4_identity = { 0.0f, 0.0f, 0.0f, 1.0f };

#define float6_zero (float6) { 0, 0, 0, 0, 0, 0 }

static const float4x4 float4x4_zero = {
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f }
};
static const float4x4 float4x4_identity = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f }
};

#define double3_zero (double3) { 0, 0, 0 }

#define uint2_zero (uint2) { 0, 0 }
