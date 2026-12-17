// a shape drawn: each pixel's depth in from its edge (0 its edge pixels, negative outside), for fills and outlines
//  - a box: its pixels' distance from its nearest side; its corners cut (corner pixels, as it's drawn: a frame's) also
//    its distance from those
//  - a circle: its radius less its distance from its centre; a triangle: its rows narrowing to its point
//  - a union: its children's deepest, a scale: its input scaled about its bounds' centre (as shapes3)
#define shape2_outside -32768

typedef struct {
    float2 lower;
    float2 upper;
} Shape2Bounds;

typedef struct {
    float2 scale;
    float2 offset;
} Shape2Transform;

static inline void shape2_bounds_add(Shape2Bounds* bounds, float2 lower, float2 upper) {
    bounds->lower.x = float_min(bounds->lower.x, lower.x);
    bounds->lower.y = float_min(bounds->lower.y, lower.y);
    bounds->upper.x = float_max(bounds->upper.x, upper.x);
    bounds->upper.y = float_max(bounds->upper.y, upper.y);
}

// its extent (fractions), upper below lower if it has none
static Shape2Bounds shape2_bounds_path(ecs* world, entity shape, const ShapePath* parent) {
    Shape2Bounds bounds = { { 1e9f, 1e9f }, { -1e9f, -1e9f } };
    if (!zox_valid(shape) || shape_on_path(parent, shape)) {
        return bounds;
    }
    const ShapePath path = { shape, parent };
    if (zox_has(shape, Shape2Position) && zox_has(shape, Shape2Size)) {
        const float2 position = zox_getv(shape, Shape2Position);
        const float2 size = zox_getv(shape, Shape2Size);
        shape2_bounds_add(&bounds, position, float2_add(position, size));
    }
    if (zox_has(shape, Shape2Scale)) {
        const Shape2Bounds input = shape2_bounds_path(world, zox_get_link(world, shape, Shape2InputLink), &path);
        if (input.upper.x >= input.lower.x) {
            const float2 scale = zox_getv(shape, Shape2Scale);
            const float2 centre = { (input.lower.x + input.upper.x) / 2, (input.lower.y + input.upper.y) / 2 };
            const float2 half = { (input.upper.x - input.lower.x) * scale.x / 2, (input.upper.y - input.lower.y) * scale.y / 2 };
            shape2_bounds_add(&bounds, float2_subtract(centre, half), float2_add(centre, half));
        }
    }
    if (zox_has(shape, Shape2Union)) {
        zox_each_link(world, shape, Shape2MemberLinks, member) {
            const Shape2Bounds child = shape2_bounds_path(world, member, &path);
            if (child.upper.x >= child.lower.x) {
                shape2_bounds_add(&bounds, child.lower, child.upper);
            }
        }
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                const Shape2Bounds child = shape2_bounds_path(world, it.entities[i], &path);
                if (child.upper.x >= child.lower.x) {
                    shape2_bounds_add(&bounds, child.lower, child.upper);
                }
            }
        }
    }
    return bounds;
}

Shape2Bounds shape2_bounds(ecs* world, entity shape) {
    return shape2_bounds_path(world, shape, NULL);
}

// a box's depth at x, y: its distance from its nearest side, and from its corners cut by corner
static inline int shape2_box_depth(int x, int y, int x0, int y0, int x1, int y1, int corner) {
    const int left = x - x0, right = x1 - 1 - x, bottom = y - y0, top = y1 - 1 - y;
    const int d = int_min(int_min(left, right), int_min(bottom, top));
    if (!corner || d < 0) {
        return d;
    }
    return int_min(d, int_min(int_min(left + bottom, right + bottom), int_min(left + top, right + top)) - corner);
}

static inline int shape2_pixel(float fraction, int size) {
    return (int) floorf(fraction * size + 0.5f);
}

// a leaf's depths, kept where deeper than depth's
static void shape2_depth_leaf(ecs* world, entity shape, Shape2Transform transform, int2 size, int corner, int* depth) {
    const float2 position = zox_getv(shape, Shape2Position);
    const float2 extent = zox_getv(shape, Shape2Size);
    const int x0 = shape2_pixel(position.x * transform.scale.x + transform.offset.x, size.x);
    const int y0 = shape2_pixel(position.y * transform.scale.y + transform.offset.y, size.y);
    const int x1 = shape2_pixel((position.x + extent.x) * transform.scale.x + transform.offset.x, size.x);
    const int y1 = shape2_pixel((position.y + extent.y) * transform.scale.y + transform.offset.y, size.y);
    if (x1 <= x0 || y1 <= y0) {
        return;
    }
    const byte circle = zox_has(shape, Shape2Circle);
    const byte triangle = zox_has(shape, Shape2Triangle);
    const int radius = circle ? (int) (size.y * zox_getv(shape, Shape2Radius) * transform.scale.y) : 0;
    const int2 centre = { x0 + (x1 - x0) / 2, y0 + (y1 - y0) / 2 };
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            int d;
            if (circle) {
                // from pixel centres, so it's even about its centre (2x + 1 half pixels)
                const int dx = 2 * x + 1 - (x0 + x1), dy = 2 * y + 1 - (y0 + y1);
                d = radius - (int) (sqrtf(dx * dx + dy * dy) / 2);   // truncated, as the old icons: a corner 4.95 from 4 is its edge
            } else {
                d = shape2_box_depth(x, y, x0, y0, x1, y1, corner);
                if (triangle && d >= 0) {
                    const int top = y1 - 1 - y;
                    // its half width narrows to 0 at its top row
                    const int half = (top * (centre.x - x0)) / int_max(y1 - 1 - y0, 1);
                    d = int_min(d, half - abs_integer(x - centre.x));
                }
            }
            int* at = &depth[y * size.x + x];
            if (d > *at) {
                *at = d;
            }
        }
    }
}

static void shape2_depth_transform(ecs* world, entity shape, Shape2Transform transform, int2 size, int corner, int* depth, const ShapePath* parent) {
    if (!zox_valid(shape) || shape_on_path(parent, shape)) {
        return;
    }
    if (zox_has(shape, Shape2Position) && zox_has(shape, Shape2Size)) {
        shape2_depth_leaf(world, shape, transform, size, corner, depth);
        return;
    }
    const ShapePath path = { shape, parent };
    if (zox_has(shape, Shape2Scale)) {
        const entity input = zox_get_link(world, shape, Shape2InputLink);
        const Shape2Bounds bounds = shape2_bounds_path(world, input, &path);
        if (bounds.upper.x < bounds.lower.x) {
            return;
        }
        const float2 scale = zox_getv(shape, Shape2Scale);
        const float2 pivot = {
            (bounds.lower.x + bounds.upper.x) / 2 * transform.scale.x + transform.offset.x,
            (bounds.lower.y + bounds.upper.y) / 2 * transform.scale.y + transform.offset.y };
        const Shape2Transform nested = {
            { transform.scale.x * scale.x, transform.scale.y * scale.y },
            { pivot.x + (transform.offset.x - pivot.x) * scale.x, pivot.y + (transform.offset.y - pivot.y) * scale.y } };
        shape2_depth_transform(world, input, nested, size, corner, depth, &path);
        return;
    }
    if (zox_has(shape, Shape2Union)) {
        zox_each_link(world, shape, Shape2MemberLinks, member) {
            shape2_depth_transform(world, member, transform, size, corner, depth, &path);
        }
        iter it = zox_children(world, shape);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                shape2_depth_transform(world, it.entities[i], transform, size, corner, depth, &path);
            }
        }
    }
}

// shape drawn over a texture of size, its boxes' corners cut by corner pixels: depth its size.x * size.y pixels'
//  depths (shape2_outside where it isn't)
void shape2_depth(ecs* world, entity shape, int2 size, int corner, int* depth) {
    for (int i = 0; i < size.x * size.y; i++) {
        depth[i] = shape2_outside;
    }
    shape2_depth_transform(world, shape, (Shape2Transform) { float2_one, float2_zero }, size, corner, depth, NULL);
}

// the whole texture as a box (no shape)
void shape2_depth_whole(int2 size, int corner, int* depth) {
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            depth[y * size.x + x] = shape2_box_depth(x, y, 0, 0, size.x, size.y, corner);
        }
    }
}
