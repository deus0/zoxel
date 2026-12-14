// 3D uis (element3), premultiplied: a texture, or a mask coloured by its element's fill and outline (as ui.frag)
uniform float brightness;
uniform float alpha;           // the canvas's fade (DistanceFade), 1 for most
uniform float alpha_cutoff;    // 0 (see through pixels discarded), 0.5 writing a 3D ui's depth (only its solid parts)
uniform float mask;
uniform vec4 fill_color;
uniform vec4 outline_color;
uniform vec4 clip;      // in its mesh's plane: left, right, bottom, top; a masked list's rows cut at its edges (LayoutClip)
uniform sampler2D zexture;
in vec3 vertex_color_frag;
in vec2 uv;
in vec2 local;
out vec4 frag_color;

void main() {
    if (local.x < clip.x || local.x > clip.y || local.y < clip.z || local.y > clip.w) {
        discard;
    }
    vec4 c = texture(zexture, uv);
    c = mask > 0.5 ? zox_ui_masked(c, mask, fill_color, outline_color) : vec4(c.rgb * c.a, c.a);
    c *= alpha;
    if (c.a <= alpha_cutoff) {
        discard;
    }
    frag_color = vec4(zox_fog(c.rgb * vertex_color_frag * brightness / c.a) * c.a, c.a);
}
