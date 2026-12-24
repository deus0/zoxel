// a mesh in two places at once, half through a portal: drawn where it is, up to one plane, and again carried to where it's
//  coming out, from another. On the body and each mesh under it (fun/split.c)
typedef struct {
    float4x4 carry;         // after its own matrix: its other place
    float4 here, there;     // planes in the world (dot(xyz, point) + w), what's in front of them drawn
} MeshSplit;
zoxc_custom(MeshSplit);
