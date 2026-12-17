// tst: shape2_depth, 2D shapes drawn as each pixel's depth in from their edge (shapes2/fun)
//  - a box over an 8x8 texture: its edge pixels 0, its centre 3, outside negative
//  - its corners cut by 2: its corner pixel outside, its depth also its distance from its corners
//  - a union of two half boxes: the whole texture, depths from each half's own sides
//  - a scale of a half box: centred on it, half its width
//  - a circle (radius 0.5 of 8): its centre 4 deep, its side 1 (3.5 away from pixel
//    centres), its corner its edge (4.95 truncated, as the old icons drew); a triangle: its top row its point
//  - deleting a union deletes its children, a scale doesn't own its input
//  - run: bash bsh/tst.sh shape2_depth
static int zox_tst_shape2_at(const int* depth, int x, int y) {
    return depth[y * 8 + x];
}

void zox_tst_shape2_depth_check(ecs* world) {
    const int2 size = int2_single(8);
    int depth[64];
    const entity box = spawn_shape2_box(world, float2_zero, float2_one);
    shape2_depth(world, box, size, 0, depth);
    zox_tst_check(zox_tst_shape2_at(depth, 0, 0) == 0 && zox_tst_shape2_at(depth, 7, 3) == 0 &&
        zox_tst_shape2_at(depth, 3, 3) == 3 && zox_tst_shape2_at(depth, 4, 4) == 3, "a box's depths are wrong");
    shape2_depth(world, box, size, 2, depth);
    zox_tst_check(zox_tst_shape2_at(depth, 0, 0) < 0 && zox_tst_shape2_at(depth, 1, 0) < 0 &&
        zox_tst_shape2_at(depth, 2, 0) == 0 && zox_tst_shape2_at(depth, 1, 1) == 0 && zox_tst_shape2_at(depth, 3, 3) == 3,
        "cut corners' depths are wrong [%i %i %i]", zox_tst_shape2_at(depth, 1, 0), zox_tst_shape2_at(depth, 2, 0),
        zox_tst_shape2_at(depth, 1, 1));
    zox_delete(box);
    const entity both = spawn_shape2_union(world);
    const entity left = spawn_shape2_box(world, float2_zero, (float2) { 0.5f, 1 });
    shape2_union_add(world, both, left);
    shape2_union_add(world, both, spawn_shape2_box(world, (float2) { 0.5f, 0 }, (float2) { 0.5f, 1 }));
    shape2_depth(world, both, size, 0, depth);
    int outside = 0;
    for (int i = 0; i < 64; i++) {
        outside += depth[i] < 0;
    }
    zox_tst_check(!outside && zox_tst_shape2_at(depth, 3, 4) == 0 && zox_tst_shape2_at(depth, 1, 4) == 1,
        "a union's depths are wrong ([%i] outside)", outside);
    const entity shared = spawn_shape2_union(world);
    shape2_union_reference(world, shared, left);
    shape2_depth(world, shared, size, 0, depth);
    zox_tst_check(zox_tst_shape2_at(depth, 1, 4) == 1 && zox_tst_shape2_at(depth, 7, 4) < 0,
        "a referenced Shape2 member did not render");
    zox_delete(shared);
    zox_tst_check(zox_get_parent(world, left) == both, "deleting the reference changed its member's owner");
    const entity half = spawn_shape2_scale(world, left, (float2) { 0.5f, 1 });
    shape2_depth(world, half, size, 0, depth);
    zox_tst_check(zox_tst_shape2_at(depth, 0, 4) < 0 && zox_tst_shape2_at(depth, 1, 4) == 0 &&
        zox_tst_shape2_at(depth, 2, 4) == 0 && zox_tst_shape2_at(depth, 3, 4) < 0, "a scale isn't centred on its input");
    const Shape2Bounds bounds = shape2_bounds(world, half);
    zox_tst_check(fabsf(bounds.lower.x - 0.125f) < 0.001f && fabsf(bounds.upper.x - 0.375f) < 0.001f,
        "a scale's bounds are wrong");
    zox_delete(both);
    zox_tst_check(!zox_valid(left) && zox_valid(half), "a union's children outlived it, or a scale was owned by it");
    zox_delete(half);
    const entity circle = spawn_shape2_circle(world, float2_zero, float2_one, 0.5f);
    shape2_depth(world, circle, size, 0, depth);
    zox_tst_check(zox_tst_shape2_at(depth, 4, 4) == 4 && zox_tst_shape2_at(depth, 0, 0) == 0 &&
        zox_tst_shape2_at(depth, 0, 4) == 1, "a circle's depths are wrong");
    zox_delete(circle);
    const entity triangle = spawn_shape2_triangle(world, float2_zero, float2_one);
    shape2_depth(world, triangle, size, 0, depth);
    zox_tst_check(zox_tst_shape2_at(depth, 4, 7) == 0 && zox_tst_shape2_at(depth, 3, 7) < 0 &&
        zox_tst_shape2_at(depth, 0, 0) == 0 && zox_tst_shape2_at(depth, 0, 6) < 0, "a triangle's depths are wrong");
    zox_delete(triangle);
}
