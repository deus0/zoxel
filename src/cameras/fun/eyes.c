// A camera drawn into a texture for a headset's two eyes (CameraCarry) has both their pictures in it, side by side
//  - apart by a gap: what reads round a pixel (an outline's taps, a smoothed one) stays in its own eye's
#define camera_eyes_gap 16

// the size of both, from an eye's
static inline int2 camera_eyes_size(int2 eye) {
    return (int2) { eye.x * 2 + camera_eyes_gap, eye.y };
}

// where an eye (0 left, 1 right) is in it, pixels: its position xy and size zw
static inline float4 camera_eye_viewport(int2 size, byte eye) {
    const int width = (size.x - camera_eyes_gap) / 2;
    return (float4) { eye * (width + camera_eyes_gap), 0, width, size.y };
}

// after a projection: what lands across a viewport lands on that part of the whole
static inline float4x4 float4x4_to_viewport(float4 viewport, int2 size) {
    float4x4 m = float4x4_identity;
    m.x.x = viewport.z / size.x;
    m.y.y = viewport.w / size.y;
    m.w.x = (2 * viewport.x + viewport.z) / size.x - 1;
    m.w.y = (2 * viewport.y + viewport.w) / size.y - 1;
    return m;
}
