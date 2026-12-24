layout(location=0) in vec3 vertex_position;    // -0.5 to 0.5 across and up
uniform highp mat4 mvp_matrix;
uniform highp mat4 view_matrix;     // to where its view (the camera past its other portal) has this point on its picture
uniform vec4 size;                  // its width and height, metres
out vec2 place;                     // metres from its middle
out highp vec3 view_point;

void main() {
    gl_Position = zox_eye(mvp_matrix * vec4(vertex_position, 1));
    place = vertex_position.xy * size.xy;
    view_point = (view_matrix * vec4(vertex_position, 1)).xyw;
}
