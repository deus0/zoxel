// a particle drawn as a mesh, one an instance (src/particles/fun/draw.c)
//  - 2D ones have the 2s, 3D ones the others: what a particle hasn't reads as zeros and turns or moves nothing
in vec3 vertex_position;
in vec4 vertex_color;   // its shade, its alpha its glow
in vec3 position;
in vec2 position2;
in vec4 rotation;
in float rotation2;
in vec4 color;
in float alpha;         // its fade
in float size;
in float brightness;    // lit: the sky's light on it, else past 1 past white
in float block_brightness;
uniform mat4 camera_matrix;
uniform float unit;     // a size 1 particle's scale
uniform float depth;
uniform float opacity;
uniform float lit;      // 1 lit by the world as a vox model is
const float GLOW = 3.0; // a vertex's glow, up to this much past white (vox_instance.vert)
out vec4 frag_color;

void main() {
    vec3 v = vertex_position * size * unit;
    v += 2.0 * cross(rotation.xyz, cross(rotation.xyz, v) + rotation.w * v);
    float c = cos(rotation2), s = sin(rotation2);
    v.xy = vec2(v.x * c - v.y * s, v.x * s + v.y * c);
    gl_Position = zox_eye(camera_matrix * vec4(v + position + vec3(position2, depth), 1.0));
    vec3 light = lit > 0.5 ? zox_lit(brightness, block_brightness, vertex_color.a) : vec3(brightness);
    frag_color = vec4(vertex_color.rgb * (1.0 + vertex_color.a * GLOW) * color.rgb * light, color.a * alpha * opacity);
}
