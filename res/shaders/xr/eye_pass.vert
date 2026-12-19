// a headset eye's post pass (src/xr/fun/eye_target.c): a triangle over the eye, its target's uv, flipped into a
//  headset's top down images (flip_y 1, gl's): the target's drawn y up
//  - zox_views_pass: with multiview both eyes in one pass (eye_pass.frag reads each eye's layer)
#define zox_views_pass
uniform float flip_y;
out vec2 uv;

void main() {
    vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    uv = corner;
    vec2 at = corner * 2.0 - 1.0;
    gl_Position = vec4(at.x, flip_y > 0.5 ? -at.y : at.y, 0.0, 1.0);
}
