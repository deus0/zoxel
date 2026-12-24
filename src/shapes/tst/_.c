#include "shapes2.c"
#include "shape2_box.c"
#include "shapes3.c"

typedef struct {
    int count;
    byte3 positions[4];
    byte3 sizes[4];
} Shape3TestBoxes;

static void zox_tst_shape_box(byte3 position, byte3 size, void* data) {
    Shape3TestBoxes* boxes = data;
    if (boxes->count < 4) {
        boxes->positions[boxes->count] = position;
        boxes->sizes[boxes->count] = size;
    }
    boxes->count++;
}

static byte zox_tst_shape_scale_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_shape_scale_check(ecs* world) {
    const entity root = zox_new();
    const entity outer = spawn_shape3_union(world);
    zox_set_parent_non_fragment(world, outer, root);
    shape3_union_add(world, outer, spawn_shape3_box(world, byte3_zero, byte3_single(4)));
    shape3_union_add(world, outer, spawn_shape3_box(world, (byte3) { 4, 0, 0 }, byte3_single(4)));
    const Shape3Bounds bounds = shape3_bounds(world, outer);
    zox_tst_check(int3_equals(bounds.lower, int3_zero) && int3_equals(bounds.upper, (int3) { 8, 4, 4 }),
        "the union bounds are wrong");
    const entity inner = spawn_shape3_inset(world, outer, 1);
    zox_set_parent_non_fragment(world, inner, root);
    Shape3TestBoxes boxes = { 0 };
    shape3_visit_boxes(world, inner, zox_tst_shape_box, &boxes);
    zox_tst_check(boxes.count == 2, "the scaled union produced [%i] boxes", boxes.count);
    for (int i = 0; i < boxes.count && i < 4; i++) {
        zox_log("[tst] inset box [%i]: [%i %i %i] size [%i %i %i]", i, boxes.positions[i].x, boxes.positions[i].y,
            boxes.positions[i].z, boxes.sizes[i].x, boxes.sizes[i].y, boxes.sizes[i].z);
    }
    const byte ordered = byte3_equals(boxes.positions[0], byte3_single(1)) &&
        byte3_equals(boxes.positions[1], (byte3) { 4, 1, 1 });
    const byte reversed = byte3_equals(boxes.positions[1], byte3_single(1)) &&
        byte3_equals(boxes.positions[0], (byte3) { 4, 1, 1 });
    const byte3 inset_size = { 3, 2, 2 };
    zox_tst_check(boxes.count == 2 && (ordered || reversed) && byte3_equals(boxes.sizes[0], inset_size) &&
        byte3_equals(boxes.sizes[1], inset_size), "the inset boxes do not preserve the union's centre");
    zox_delete(root);
    zox_tst_check(!zox_valid(outer) && !zox_valid(inner), "deleting the blueprint left its shape outputs alive");
}

static void zox_tst_shape_shared_check(ecs* world) {
    const entity realm = zox_new();
    const entity first = zox_new(), second = zox_new();
    const entity geometry = spawn_shape3_sphere(world, byte3_zero, 8);
    zox_set_parent_non_fragment(world, geometry, realm);
    const entity union_a = spawn_shape3_union(world), union_b = spawn_shape3_union(world);
    zox_set_parent_non_fragment(world, union_a, first);
    zox_set_parent_non_fragment(world, union_b, second);
    shape3_union_reference(world, union_a, geometry);
    const entity shifted = spawn_shape3_translation(world, geometry, (float3) { 10, 0, 0 });
    zox_set_parent_non_fragment(world, shifted, second);
    shape3_union_reference(world, union_b, shifted);
    const entity cutout = spawn_shape3_box(world, (byte3) { 12, 2, 2 }, byte3_single(4));
    zox_set_parent_non_fragment(world, cutout, second);
    const entity carved = spawn_shape3_subtraction(world, union_b, cutout);
    zox_set_parent_non_fragment(world, carved, second);

    const float3 centre = { 4, 4, 4 }, moved = { 14, 4, 4 };
    zox_tst_check(shape3_contains(world, union_a, centre) && !shape3_contains(world, union_a, (float3) { 0, 0, 0 }) &&
        !shape3_contains(world, union_a, moved) && shape3_contains(world, union_b, moved),
        "shared geometry changed with another graph's transform or lost its curved edge");
    const Shape3Bounds bounds = shape3_bounds(world, carved);
    zox_tst_check(bounds.lower.x == 10 && bounds.upper.x == 18 &&
        !shape3_contains(world, carved, moved) && shape3_contains(world, carved, (float3) { 11, 4, 4 }),
        "translated bounds or subtraction did not follow the linked volume");
    zox_delete(first);
    zox_tst_check(zox_get_parent(world, geometry) == realm && shape3_contains(world, union_b, moved),
        "deleting a consumer destroyed the realm shape");
    zox_delete(realm);
    zox_tst_check(!zox_valid(geometry) && !shape3_contains(world, union_b, moved),
        "realm cleanup left its shape or a live geometry reference behind");
    zox_delete(second);
}

static void zox_tst_shape_voxel(int3 position, void* data) {
    (void) position;
    int* occupied = data;
    ++*occupied;
}

static void zox_tst_shape_geometry_check(ecs* world) {
    const entity base = spawn_shape3_volume(world, shape3_box, float3_zero, float3_one);
    const entity cut = spawn_shape3_volume(world, shape3_box, (float3) { 0.5f, 0, 0 }, (float3) { 0.5f, 1, 1 });
    const entity carved = spawn_shape3_subtraction(world, base, cut);
    for (int depth = 4; depth <= 6; depth++) {
        const int size = 1 << depth;
        const Shape3Transform transform = { float3_single(size), float3_zero };
        int occupied = 0;
        shape3_visit_occupied(world, carved, transform, int3_single(size), zox_tst_shape_voxel, &occupied);
        zox_tst_check(occupied == size * size * size / 2,
            "subtracting half a unit box occupied [%i] voxels at depth [%i]", occupied, depth);
    }
    const entity cylinder = spawn_shape3_volume(world, shape3_cylinder, float3_zero, float3_one);
    const entity cone = spawn_shape3_volume(world, shape3_cone, float3_zero, float3_one);
    const float3 upper = { 0.8f, 0.8f, 0.5f }, lower = { 0.8f, 0.2f, 0.5f };
    zox_tst_check(shape3_contains(world, cylinder, upper) && shape3_contains(world, cone, lower) &&
        !shape3_contains(world, cone, upper), "the cone should narrow towards its top");
    zox_delete(cone);
    zox_delete(cylinder);
    zox_delete(carved);
    zox_delete(cut);
    zox_delete(base);
}

void zox_tsts_shapes() {
    zox_tst_add("shape_scale", zox_tst_shape_scale_ready, zox_tst_shape_scale_check, 30);
    zox_tst_set_setup("shape_scale", NULL, 1);
    zox_tst_add("shape_shared", zox_tst_shape_scale_ready, zox_tst_shape_shared_check, 30);
    zox_tst_set_setup("shape_shared", NULL, 1);
    zox_tst_add("shape_geometry", zox_tst_shape_scale_ready, zox_tst_shape_geometry_check, 30);
    zox_tst_set_setup("shape_geometry", NULL, 1);
    zox_tst_add("shape2_depth", zox_tst_shape_scale_ready, zox_tst_shape2_depth_check, 30);
    zox_tst_set_setup("shape2_depth", NULL, 1);
    zox_tst_add("shape2_box", zox_tst_shape_scale_ready, zox_tst_shape2_box_check, 30);
    zox_tst_set_setup("shape2_box", NULL, 1);
    zox_tst_add("shape3_solids", zox_tst_shape_scale_ready, zox_tst_shape3_solids_check, 30);
    zox_tst_set_setup("shape3_solids", NULL, 1);
}
