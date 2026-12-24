layout(location=0) in vec3 vertex_position;
layout(location=1) in vec4 vertex_color;     // its colour, its alpha its glow
const float GLOW = 3.0;   // a vertex's glow (its colour's alpha, doc/plans/hdr.md): up to this much past white

layout(location=2) in vec4 bone_index;    // two bones, the second's weight (bones/sys/generate.c), 0-1 bytes
uniform mat4 mvp_matrix;
// a bone's matrix as 3 rows, its pivot folded in (weights_render.c): 64 in 192 vectors, under GLES's 256
uniform vec4 bone_rows[192];
uniform float brightness;          // the sky's light on its character (Brightness)
uniform float block_brightness;    // blocks' light on it (BlockBrightness)
uniform float paint_weights;  // 1: coloured by bone, mixed at joints by weight (the Paint Weights setting)
out vec3 vertex_color_frag;

// a bone's paint: hues spread by the golden ratio, so neighbouring bones differ
vec3 bone_paint(int bone) {
    float hue = fract(float(bone) * 0.618034);
    return clamp(abs(fract(hue + vec3(0.0, 2.0 / 3.0, 1.0 / 3.0)) * 6.0 - 3.0) - 1.0, 0.0, 1.0) * 0.8 + 0.2;
}

vec4 bone_skin(int bone, vec4 p) {
    return vec4(dot(bone_rows[bone * 3], p), dot(bone_rows[bone * 3 + 1], p), dot(bone_rows[bone * 3 + 2], p), 1);
}

uniform vec4 split_plane;     // half through a portal (MeshSplit): what's behind it is cut, 0 0 0 0 none
out float split_side;

void main() {
    // blended at joints: moved by both bones, by the second's weight
    int a = int(bone_index.x * 255.0 + 0.5);
    int b = int(bone_index.y * 255.0 + 0.5);
    vec4 position_a = bone_skin(a, vec4(vertex_position, 1));
    vec4 position_b = bone_skin(b, vec4(vertex_position, 1));
    vec4 final_position = mix(position_a, position_b, bone_index.z);
    gl_Position = zox_eye(mvp_matrix * final_position);
    split_side = dot(split_plane, final_position);
    vertex_color_frag = paint_weights > 0.5 ? mix(bone_paint(a), bone_paint(b), bone_index.z) : vertex_color.rgb * (1.0 + vertex_color.a * GLOW) * zox_lit(brightness, block_brightness, vertex_color.a);
}
