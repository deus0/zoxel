layout(location=0) in vec3 vertex_position;    // -0.5 to 0.5 across and up
uniform highp mat4 mvp_matrix;
uniform highp mat4 view_matrix;     // to where its view (the camera past its other portal) has this point on its picture
uniform highp vec2 across;          // the picture's part of the view's texture, from and to: a headset's eyes share one
uniform highp vec4 outline_plane;   // the picture's depth to metres: its near plane is the way out, not square to it
#ifdef zox_multiview
uniform highp mat4 right_matrix;    // both eyes in one pass: the right one's
uniform highp vec2 right_across;
uniform highp vec4 right_plane;
#endif
uniform vec4 size;                  // its width and height, metres
out vec2 place;                     // metres from its middle
out highp vec3 view_point;
flat out highp vec2 view_across;
flat out highp vec4 view_plane;

void main() {
    gl_Position = zox_eye(mvp_matrix * vec4(vertex_position, 1));
    place = vertex_position.xy * size.xy;
    highp mat4 to_view = view_matrix;
    view_across = across;
    view_plane = outline_plane;
#ifdef zox_multiview
    if (int(zox_view_index) == 1) {
        to_view = right_matrix;
        view_across = right_across;
        view_plane = right_plane;
    }
#endif
    view_point = (to_view * vec4(vertex_position, 1)).xyw;
}
