layout(location=0) in vec3 vertex_position;
uniform mat4 mvp_matrix;

void main() {
    gl_Position = zox_eye(mvp_matrix * vec4(vertex_position, 1));
}
