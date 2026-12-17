#include "primitive.c"

typedef struct {
    int3 lower, upper;
} Shape3Bounds;

typedef struct {
    float3 lower, upper;
} Shape3BoundsF;

typedef struct {
    float3 scale, offset;
} Shape3Transform;

typedef void (*shape3_box_visitor)(byte3 position, byte3 size, void* data);
typedef void (*shape3_voxel_visitor)(int3 position, void* data);

static byte shape3_valid_bounds(Shape3BoundsF box) {
    return box.lower.x <= box.upper.x && box.lower.y <= box.upper.y && box.lower.z <= box.upper.z;
}

static Shape3BoundsF shape3_transform_bounds(Shape3BoundsF box, Shape3Transform transform) {
    return (Shape3BoundsF) {
        float3_add(float3_multiply(box.lower, transform.scale), transform.offset),
        float3_add(float3_multiply(box.upper, transform.scale), transform.offset),
    };
}

static void shape3_extend_bounds(Shape3BoundsF* bounds, Shape3BoundsF part) {
    if (shape3_valid_bounds(part)) {
        bounds->lower = (float3) { fminf(bounds->lower.x, part.lower.x), fminf(bounds->lower.y, part.lower.y),
            fminf(bounds->lower.z, part.lower.z) };
        bounds->upper = (float3) { fmaxf(bounds->upper.x, part.upper.x), fmaxf(bounds->upper.y, part.upper.y),
            fmaxf(bounds->upper.z, part.upper.z) };
    }
}

static byte shape3_is_leaf(ecs* world, entity shape) {
    return zox_has(shape, Shape3Volume) || (zox_has(shape, Shape3Position) && zox_has(shape, Shape3Size));
}

static Shape3BoundsF shape3_leaf_bounds(ecs* world, entity shape) {
    const Shape3Volume* volume = zox_get(shape, Shape3Volume);
    if (volume) {
        return (Shape3BoundsF) { volume->position, float3_add(volume->position, volume->size) };
    }
    const float3 position = byte3_to_float3(zox_getv(shape, Shape3Position));
    const float3 extent = byte3_to_float3(zox_getv(shape, Shape3Size));
    return (Shape3BoundsF) { position, float3_add(position, extent) };
}

static Shape3Transform shape3_input_transform(ecs* world, entity shape, Shape3BoundsF input) {
    const Shape3Scale* scale = zox_get(shape, Shape3Scale);
    const Shape3Translation* translation = zox_get(shape, Shape3Translation);
    Shape3Transform result = { scale ? scale->value : float3_one, translation ? translation->value : float3_zero };
    if (scale) {
        const float3 centre = float3_scale(float3_add(input.lower, input.upper), 0.5f);
        result.offset = float3_add(result.offset, float3_sub(centre, float3_multiply(centre, scale->value)));
    }
    return result;
}

static Shape3BoundsF shape3_bounds_path(ecs* world, entity shape, const ShapePath* parent) {
    Shape3BoundsF bounds = { { INFINITY, INFINITY, INFINITY }, { -INFINITY, -INFINITY, -INFINITY } };
    if (!zox_valid(shape) || shape_on_path(parent, shape)) {
        return bounds;
    }
    if (shape3_is_leaf(world, shape)) {
        return shape3_leaf_bounds(world, shape);
    }
    const ShapePath path = { shape, parent };
    if (zox_has(shape, Shape3Union)) {
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                shape3_extend_bounds(&bounds, shape3_bounds_path(world, it.entities[i], &path));
            }
        }
        zox_each_link(world, shape, Shape3MemberLinks, member) {
            shape3_extend_bounds(&bounds, shape3_bounds_path(world, member, &path));
        }
    } else {
        const entity input = zox_get_link(world, shape, Shape3InputLink);
        const Shape3BoundsF box = shape3_bounds_path(world, input, &path);
        if (shape3_valid_bounds(box)) {
            shape3_extend_bounds(&bounds, shape3_transform_bounds(box, shape3_input_transform(world, shape, box)));
        }
    }
    return bounds;
}

Shape3BoundsF shape3_bounds_f(ecs* world, entity shape) {
    return shape3_bounds_path(world, shape, NULL);
}

Shape3Bounds shape3_bounds(ecs* world, entity shape) {
    const Shape3BoundsF box = shape3_bounds_f(world, shape);
    if (!shape3_valid_bounds(box)) {
        return (Shape3Bounds) { int3_single(255), int3_single(-1) };
    }
    return (Shape3Bounds) {
        { floorf(box.lower.x), floorf(box.lower.y), floorf(box.lower.z) },
        { ceilf(box.upper.x), ceilf(box.upper.y), ceilf(box.upper.z) },
    };
}

static float3 shape3_inverse_point(float3 point, Shape3Transform transform) {
    point = float3_sub(point, transform.offset);
    return (float3) { point.x / transform.scale.x, point.y / transform.scale.y, point.z / transform.scale.z };
}

static byte shape3_positive_scale(float3 scale) {
    return scale.x > 0 && scale.y > 0 && scale.z > 0;
}

static byte shape3_contains_path(ecs* world, entity shape, float3 point, const ShapePath* parent) {
    if (!zox_valid(shape) || shape_on_path(parent, shape)) {
        return 0;
    }
    if (shape3_is_leaf(world, shape)) {
        const Shape3BoundsF box = shape3_leaf_bounds(world, shape);
        if (point.x < box.lower.x || point.y < box.lower.y || point.z < box.lower.z ||
            point.x >= box.upper.x || point.y >= box.upper.y || point.z >= box.upper.z) {
            return 0;
        }
        const Shape3Volume* volume = zox_get(shape, Shape3Volume);
        if (!volume || volume->kind == shape3_box) {
            return 1;
        }
        const Shape3Transform normalized = {
            float3_scale(float3_sub(box.upper, box.lower), 0.5f), float3_scale(float3_add(box.lower, box.upper), 0.5f),
        };
        return shape3_primitive_contains(volume->kind, shape3_inverse_point(point, normalized));
    }
    const ShapePath path = { shape, parent };
    if (zox_has(shape, Shape3Union)) {
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                if (shape3_contains_path(world, it.entities[i], point, &path)) {
                    zox_children_end(it);
                    return 1;
                }
            }
        }
        zox_each_link(world, shape, Shape3MemberLinks, member) {
            if (shape3_contains_path(world, member, point, &path)) {
                return 1;
            }
        }
        return 0;
    }
    const entity input = zox_get_link(world, shape, Shape3InputLink);
    if (zox_has(shape, Shape3Scale) || zox_has(shape, Shape3Translation)) {
        const Shape3BoundsF box = shape3_bounds_path(world, input, &path);
        const Shape3Transform transform = shape3_input_transform(world, shape, box);
        if (!shape3_valid_bounds(box) || !shape3_positive_scale(transform.scale)) {
            return 0;
        }
        point = shape3_inverse_point(point, transform);
    }
    if (!shape3_contains_path(world, input, point, &path)) {
        return 0;
    }
    return !shape3_contains_path(world, zox_get_link(world, shape, Shape3CutoutLink), point, &path);
}

byte shape3_contains(ecs* world, entity shape, float3 point) {
    return shape3_contains_path(world, shape, point, NULL);
}

void shape3_visit_occupied(ecs* world, entity shape, Shape3Transform transform, int3 limit,
    shape3_voxel_visitor visitor, void* data)
{
    const Shape3BoundsF origin = shape3_bounds_f(world, shape);
    if (!shape3_valid_bounds(origin) || !shape3_positive_scale(transform.scale)) {
        return;
    }
    const Shape3BoundsF box = shape3_transform_bounds(origin, transform);
    const int3 lower = { fmaxf(0, floorf(box.lower.x)), fmaxf(0, floorf(box.lower.y)), fmaxf(0, floorf(box.lower.z)) };
    const int3 upper = { fminf(limit.x, ceilf(box.upper.x)), fminf(limit.y, ceilf(box.upper.y)), fminf(limit.z, ceilf(box.upper.z)) };
    for (int z = lower.z; z < upper.z; z++)
    for (int y = lower.y; y < upper.y; y++)
    for (int x = lower.x; x < upper.x; x++) {
        const float3 point = shape3_inverse_point((float3) { x + 0.5f, y + 0.5f, z + 0.5f }, transform);
        if (shape3_contains(world, shape, point)) {
            visitor((int3) { x, y, z }, data);
        }
    }
}

static byte shape3_volume_path(ecs* world, entity shape, const ShapePath* parent) {
    if (!zox_valid(shape) || shape_on_path(parent, shape)) {
        return 0;
    }
    if (zox_has(shape, Shape3Volume) || zox_has(shape, Shape3Translation) ||
        zox_get_link(world, shape, Shape3CutoutLink)) {
        return 1;
    }
    const ShapePath path = { shape, parent };
    if (shape3_volume_path(world, zox_get_link(world, shape, Shape3InputLink), &path)) {
        return 1;
    }
    if (zox_has(shape, Shape3Union)) {
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                if (shape3_volume_path(world, it.entities[i], &path)) {
                    zox_children_end(it);
                    return 1;
                }
            }
        }
        zox_each_link(world, shape, Shape3MemberLinks, member) {
            if (shape3_volume_path(world, member, &path)) {
                return 1;
            }
        }
    }
    return 0;
}

byte shape3_uses_occupancy(ecs* world, entity shape) {
    return shape3_volume_path(world, shape, NULL);
}

static byte3 shape3_round_corner(float3 value) {
    return (byte3) {
        clampf(roundf(value.x), 0, 255), clampf(roundf(value.y), 0, 255), clampf(roundf(value.z), 0, 255),
    };
}

// Legacy box visitors round each leaf before the model's depth conversion.
static void shape3_visit_box_path(ecs* world, entity shape, Shape3Transform transform, shape3_box_visitor visitor,
    void* data, const ShapePath* parent)
{
    if (!zox_valid(shape) || shape_on_path(parent, shape)) {
        return;
    }
    if (shape3_is_leaf(world, shape)) {
        const Shape3BoundsF box = shape3_transform_bounds(shape3_leaf_bounds(world, shape), transform);
        const byte3 start = shape3_round_corner(box.lower), end = shape3_round_corner(box.upper);
        if (end.x > start.x && end.y > start.y && end.z > start.z) {
            visitor(start, (byte3) { end.x - start.x, end.y - start.y, end.z - start.z }, data);
        }
        return;
    }
    const ShapePath path = { shape, parent };
    if (zox_has(shape, Shape3Union)) {
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                shape3_visit_box_path(world, it.entities[i], transform, visitor, data, &path);
            }
        }
        zox_each_link(world, shape, Shape3MemberLinks, member) {
            shape3_visit_box_path(world, member, transform, visitor, data, &path);
        }
    } else if (!zox_get_link(world, shape, Shape3CutoutLink)) {
        const entity input = zox_get_link(world, shape, Shape3InputLink);
        const Shape3BoundsF input_bounds = shape3_bounds_path(world, input, &path);
        if (shape3_valid_bounds(input_bounds)) {
            const Shape3Transform local = shape3_input_transform(world, shape, input_bounds);
            const Shape3Transform nested = { float3_multiply(transform.scale, local.scale),
                float3_add(transform.offset, float3_multiply(transform.scale, local.offset)) };
            shape3_visit_box_path(world, input, nested, visitor, data, &path);
        }
    }
}

void shape3_visit_boxes(ecs* world, entity shape, shape3_box_visitor visitor, void* data) {
    shape3_visit_box_path(world, shape, (Shape3Transform) { float3_one, float3_zero }, visitor, data, NULL);
}
