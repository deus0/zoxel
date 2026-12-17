// returns 1 if bit at index is set, else 0
byte get_bit(byte value, byte index) {
    return (value >> index) & 1;
}

// sets or clears bit at index
void set_bit(byte *value, byte index, byte new_state) {
    if (new_state) {
        *value |= (1 << index);
    } else {
        *value &= ~(1 << index);
    }
}

static inline float3 color_rgb_to_float3(color_rgb input) {
    return (float3) { input.r / 255.0f, input.g / 255.0f, input.b / 255.0f };
}

static inline color_rgb color_rgb_from_float3(float3 input) {
    return (color_rgb) { (int) (input.x * 255.0f), (int) (input.y * 255.0f), (int) (input.z * 255.0f) };
}

static inline color color_rgb_to_color(color_rgb input) {
    return (color) { input.r, input.g, input.b, 255 };
}

static inline color_rgb color_rgb_flip(color_rgb c) {
    return (color_rgb) { 255 - c.r, 255 - c.g, 255 - c.b };
}

void zero_memory(void* pointer, size_t size) {
    memset(pointer, 0, size);
}

#include "entity_names.c"
#include "identity.c"
#include "parent_change.c"
#include "generate.c"
#include "color.c"
#include "color_rgb.c"
