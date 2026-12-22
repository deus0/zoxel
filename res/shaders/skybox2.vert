layout(location=0) in vec2 vertex_position;
out float height;

void main() {
    vec2 corner = sign(vertex_position);
    height = corner.y * 0.5 + 0.5;
    gl_Position = vec4(corner, 0.9999, 1.0);
}
