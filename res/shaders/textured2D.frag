uniform float brightness;
uniform float alpha;
uniform sampler2D zexture;
in vec2 uv;
out vec4 color;

void main() {
    color = texture(zexture, uv);
    if (color.a == 0.0) {
        discard;    // clear pixels write no depth, what is behind them shows
    }
    color.rgb *= brightness;
    color.a *= alpha;
}
