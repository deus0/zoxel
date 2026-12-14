out vec4 frag_color;
in vec3 vertex_color_frag;
uniform float alpha;    // see through: a ghost's material's, the bones debug view's

void main() {
    frag_color = vec4(zox_fog(vertex_color_frag), alpha);
}
