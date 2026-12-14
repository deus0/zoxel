// 2D uis, premultiplied (blended one, one minus its alpha): a texture, or a mask coloured by its element's fill and
//  outline (mask 1, view.glsl zox_ui_mask)
uniform float brightness;
uniform float alpha;
uniform float mask;
uniform vec4 fill_color;
uniform vec4 outline_color;
uniform sampler2D zexture;
in vec2 uv;
out vec4 color;

void main() {
    vec4 c = texture(zexture, uv);
    c = mask > 0.5 ? zox_ui_masked(c, mask, fill_color, outline_color) : vec4(c.rgb * c.a, c.a);
    color = vec4(c.rgb * brightness, c.a) * alpha;
}
