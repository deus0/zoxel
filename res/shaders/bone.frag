#ifdef zox_outlines
// outlines (doc/features/outlines.md): the mask, its outline id and its window depth, drawn only while outlined models draw
layout(location=0) out vec4 frag_color;
layout(location=1) out uvec2 frag_mask;
uniform float outline;
#else
out vec4 frag_color;
#endif
in vec3 vertex_color_frag;
uniform float fade;     // its character streaming in or out (zox_faded), 0 drawn whole

in float split_side;     // behind the plane it's cut at (MeshSplit): under 0

void main() {
    if (split_side < 0.0 || zox_faded(fade)) {
        discard;
    }
    frag_color = vec4(zox_fog(vertex_color_frag), 1.0);
#ifdef zox_outlines
    // its depth exactly as the depth buffer has it: the pass drops it where something nearer hides it
    frag_mask = uvec2(uint(outline * 255.0 + 0.5), floatBitsToUint(gl_FragCoord.z));
#endif
}
