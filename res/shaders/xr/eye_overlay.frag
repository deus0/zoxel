// an eye's overlays, as render_texture_rgb.frag's: its vignette, the water's soak and blue, then the fade over them
//  (src/xr/fun/eye_post.c: drawn twice, the world times a colour, then one added)
uniform vec4 effect;    // x vignette, y under water, z the fade's alpha, w 1: the added draw
uniform vec4 fade;      // the fade's colour
in vec2 at;
out vec4 frag_color;

void main() {
    float kept = max(0.0, 1.0 - smoothstep(0.2, 1.0, length(at)) * effect.x) * (1.0 - effect.z);
    if (effect.w > 0.5) {
        frag_color = vec4(vec3(0.0, 0.03, 0.07) * effect.y * kept + fade.rgb * effect.z, 0.0);
    } else {
        frag_color = vec4(mix(vec3(1.0), vec3(0.6, 0.82, 1.05), effect.y) * kept, 1.0);
    }
}
