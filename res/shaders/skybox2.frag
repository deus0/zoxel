in float height;
uniform vec3 sky_top_color;
uniform vec3 sky_bottom_color;
uniform float daylight;
out vec4 frag_color;

void main() {
    vec3 sky = mix(sky_bottom_color, sky_top_color, height);
    frag_color = vec4(sky * mix(vec3(1.0), sky_tint.xyz, daylight), 1.0);
}
