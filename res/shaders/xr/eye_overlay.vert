// an eye's overlays (src/xr/fun/eye_post.c): a triangle over the eye, at its view's tangents (both eyes' match, their
//  views off centre); with multiview both eyes in one draw, each by its own (zox_views_pass)
#define zox_views_pass
uniform vec4 views[2];  // each eye's view tangents over its height: left, right, its image's bottom, top
out vec2 at;

void main() {
#ifdef zox_multiview
    vec4 view = views[int(zox_view_index)];
#else
    vec4 view = views[0];
#endif
    vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    at = vec2(mix(view.x, view.y, corner.x), mix(view.z, view.w, corner.y));
    gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
}
