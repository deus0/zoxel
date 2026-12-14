out vec4 frag_color;
in vec3 vertex_color_frag;
uniform float fade;     // its character streaming in or out (zox_faded), 0 drawn whole
uniform float alpha;    // see through: a ghost's material's, the bones debug view's

void main() {
    if (zox_faded(fade)) {
        discard;
    }
    frag_color = vec4(zox_fog(vertex_color_frag), alpha);
}
