uniform mat4 camera_matrix;
uniform vec3 position;
uniform float scale;
layout(location=0) in vec2 vertex_position;
layout(location=1) in vec2 vertex_uv;
out vec2 tile_position;
out vec2 atlas_origin;

void main() {
    gl_Position = camera_matrix * vec4(position.xy + vertex_position * scale, position.z, 1.0);
    tile_position = vertex_position;
    atlas_origin = vertex_uv;
}
