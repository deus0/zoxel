typedef struct ShapePath {
    entity shape;
    const struct ShapePath* parent;
} ShapePath;

static byte shape_on_path(const ShapePath* path, entity shape) {
    for (; path; path = path->parent) {
        if (path->shape == shape) {
            return 1;
        }
    }
    return 0;
}
