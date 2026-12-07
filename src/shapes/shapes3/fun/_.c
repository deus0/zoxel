typedef struct {
    int3 lower;
    int3 upper;
} Shape3Bounds;

typedef struct {
    float3 scale;
    float3 offset;
} Shape3Transform;

typedef void (*shape3_box_visitor)(byte3 position, byte3 size, void* data);

static inline void shape3_bounds_add(Shape3Bounds* bounds, int3 lower, int3 upper) {
    bounds->lower.x = int_min(bounds->lower.x, lower.x);
    bounds->lower.y = int_min(bounds->lower.y, lower.y);
    bounds->lower.z = int_min(bounds->lower.z, lower.z);
    bounds->upper.x = int_max(bounds->upper.x, upper.x);
    bounds->upper.y = int_max(bounds->upper.y, upper.y);
    bounds->upper.z = int_max(bounds->upper.z, upper.z);
}

Shape3Bounds shape3_bounds(ecs* world, entity shape) {
    Shape3Bounds bounds = { int3_single(255), int3_single(-1) };
    if (!zox_valid(shape)) {
        return bounds;
    }
    if (zox_has(shape, Shape3Position) && zox_has(shape, Shape3Size)) {
        const int3 position = byte3_to_int3(zox_getv(shape, Shape3Position));
        const int3 size = byte3_to_int3(zox_getv(shape, Shape3Size));
        shape3_bounds_add(&bounds, position, int3_add(position, size));
    }
    if (zox_has(shape, Shape3Union)) {
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                const Shape3Bounds child = shape3_bounds(world, it.entities[i]);
                if (child.upper.x >= 0) {
                    shape3_bounds_add(&bounds, child.lower, child.upper);
                }
            }
        }
    }
    return bounds;
}

static inline byte3 shape3_transform_byte(float3 value) {
    return (byte3) {
        clampf(roundf(value.x), 0, 255),
        clampf(roundf(value.y), 0, 255),
        clampf(roundf(value.z), 0, 255) };
}

void shape3_visit_transform(ecs* world, entity shape, Shape3Transform transform, shape3_box_visitor visitor, void* data) {
    if (!zox_valid(shape)) {
        return;
    }
    if (zox_has(shape, Shape3Position) && zox_has(shape, Shape3Size)) {
        const byte3 position = zox_getv(shape, Shape3Position);
        const byte3 size = zox_getv(shape, Shape3Size);
        const float3 lower = {
            position.x * transform.scale.x + transform.offset.x,
            position.y * transform.scale.y + transform.offset.y,
            position.z * transform.scale.z + transform.offset.z };
        const float3 upper = {
            (position.x + size.x) * transform.scale.x + transform.offset.x,
            (position.y + size.y) * transform.scale.y + transform.offset.y,
            (position.z + size.z) * transform.scale.z + transform.offset.z };
        const byte3 out = shape3_transform_byte(lower);
        const byte3 end = shape3_transform_byte(upper);
        const byte3 out_size = { end.x - out.x, end.y - out.y, end.z - out.z };
        if (out_size.x && out_size.y && out_size.z) {
            visitor(out, out_size, data);
        }
        return;
    }
    if (zox_has(shape, Shape3Scale)) {
        const entity input = zox_get_link(world, shape, Shape3InputLink);
        const Shape3Bounds bounds = shape3_bounds(world, input);
        if (bounds.upper.x < 0) {
            return;
        }
        const float3 scale = zox_getv(shape, Shape3Scale);
        float3 centre = int3_to_float3(int3_add(bounds.lower, bounds.upper));
        centre.x *= 0.5f;
        centre.y *= 0.5f;
        centre.z *= 0.5f;
        const float3 pivot = {
            centre.x * transform.scale.x + transform.offset.x,
            centre.y * transform.scale.y + transform.offset.y,
            centre.z * transform.scale.z + transform.offset.z };
        const Shape3Transform nested = {
            { transform.scale.x * scale.x, transform.scale.y * scale.y, transform.scale.z * scale.z },
            { pivot.x + (transform.offset.x - pivot.x) * scale.x,
              pivot.y + (transform.offset.y - pivot.y) * scale.y,
              pivot.z + (transform.offset.z - pivot.z) * scale.z } };
        shape3_visit_transform(world, input, nested, visitor, data);
        return;
    }
    if (zox_has(shape, Shape3Union)) {
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                shape3_visit_transform(world, it.entities[i], transform, visitor, data);
            }
        }
    }
}

void shape3_visit_boxes(ecs* world, entity shape, shape3_box_visitor visitor, void* data) {
    shape3_visit_transform(world, shape, (Shape3Transform) { float3_one, float3_zero }, visitor, data);
}
