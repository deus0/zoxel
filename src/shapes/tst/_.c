#include "shapes2.c"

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

void zox_tsts_shapes() {
    zox_tst_add("shape_scale", zox_tst_shape_scale_ready, zox_tst_shape_scale_check, 30);
    zox_tst_set_setup("shape_scale", NULL, 1);
    zox_tst_add("shape2_depth", zox_tst_shape_scale_ready, zox_tst_shape2_depth_check, 30);
    zox_tst_set_setup("shape2_depth", NULL, 1);
}
