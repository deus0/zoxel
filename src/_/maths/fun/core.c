static inline int int_min(int a, int b) {
    return a < b ? a : b;
}

static inline byte float3_equals(float3 a, float3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

