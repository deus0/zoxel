// OKLCH (Ottosson's Oklab, polar): a lightness (0 to 1), a chroma (0 to ~0.37) and a hue (degrees) that look even to
//  the eye, unlike HSV's (a yellow and a blue of one HSV value aren't as bright); realm colours are made in it
//  (ins/color.c), their ranges in it

static inline float srgb_to_linear(float x) {
    return x <= 0.04045f ? x / 12.92f : powf((x + 0.055f) / 1.055f, 2.4f);
}

static inline float linear_to_srgb(float x) {
    return x <= 0.0031308f ? 12.92f * x : 1.055f * powf(x, 1 / 2.4f) - 0.055f;
}

static inline float3 color_rgb_to_oklch(const color_rgb c) {
    const float r = srgb_to_linear(c.r / 255.0f), g = srgb_to_linear(c.g / 255.0f), b = srgb_to_linear(c.b / 255.0f);
    const float l = cbrtf(0.4122214708f * r + 0.5363325363f * g + 0.0514459929f * b);
    const float m = cbrtf(0.2119034982f * r + 0.6806995451f * g + 0.1073969566f * b);
    const float s = cbrtf(0.0883024619f * r + 0.2817188376f * g + 0.6299787005f * b);
    const float L = 0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s;
    const float A = 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s;
    const float B = 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s;
    float hue = atan2f(B, A) * 57.29577951f;
    return (float3) { L, sqrtf(A * A + B * B), hue < 0 ? hue + 360 : hue };
}

// its linear rgb, 0 if out of gamut
static inline byte oklch_to_linear(const float3 lch, float3* rgb) {
    const float h = lch.z / 57.29577951f, A = lch.y * cosf(h), B = lch.y * sinf(h);
    float l = lch.x + 0.3963377774f * A + 0.2158037573f * B;
    float m = lch.x - 0.1055613458f * A - 0.0638541728f * B;
    float s = lch.x - 0.0894841775f * A - 1.2914855480f * B;
    l = l * l * l; m = m * m * m; s = s * s * s;
    rgb->x = 4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s;
    rgb->y = -1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s;
    rgb->z = -0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s;
    const float e = 0.0001f;
    return rgb->x >= -e && rgb->x <= 1 + e && rgb->y >= -e && rgb->y <= 1 + e && rgb->z >= -e && rgb->z <= 1 + e;
}

// its chroma lowered until it fits sRGB (its lightness and hue kept)
static inline color_rgb oklch_to_color_rgb(float3 lch) {
    lch.x = lch.x < 0 ? 0 : lch.x > 1 ? 1 : lch.x;
    float3 rgb;
    for (int i = 0; i < 24 && !oklch_to_linear(lch, &rgb); i++) {
        lch.y *= 0.85f;
    }
    oklch_to_linear(lch, &rgb);
    const float r = linear_to_srgb(rgb.x < 0 ? 0 : rgb.x > 1 ? 1 : rgb.x);
    const float g = linear_to_srgb(rgb.y < 0 ? 0 : rgb.y > 1 ? 1 : rgb.y);
    const float b = linear_to_srgb(rgb.z < 0 ? 0 : rgb.z > 1 ? 1 : rgb.z);
    return (color_rgb) { (byte) (r * 255 + 0.5f), (byte) (g * 255 + 0.5f), (byte) (b * 255 + 0.5f) };
}

static inline float hue_wrap(float h) {
    h = fmodf(h, 360);
    return h < 0 ? h + 360 : h;
}

// a hue moved toward another by up to amount degrees (the shortest way round)
static inline float hue_toward(float hue, float target, float amount) {
    float d = hue_wrap(target - hue);
    d = d > 180 ? d - 360 : d;
    return hue_wrap(hue + (fabsf(d) < amount ? d : (d > 0 ? amount : -amount)));
}
