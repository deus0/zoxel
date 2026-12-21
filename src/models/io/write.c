static byte vox_write_u32(FILE* file, uint32_t value) {
    const byte bytes[] = { value, value >> 8, value >> 16, value >> 24 };
    return fwrite(bytes, sizeof(bytes), 1, file) == 1;
}

static byte vox_write_chunk(FILE* file, const char* name, uint32_t size, uint32_t children) {
    return fwrite(name, 4, 1, file) == 1 && vox_write_u32(file, size) && vox_write_u32(file, children);
}

// Visit solid leaves twice to size XYZI and then write it, without allocating a dense model.
static uint32_t vox_write_cells(FILE* file, const VoxelNode* tree, int3 bounds, int3 start, int side) {
    if (start.x >= bounds.x || start.y >= bounds.y || start.z >= bounds.z) {
        return 0;
    }
    const VoxelNode* children = get_children_VoxelNode(tree);
    if (children && side > 1) {
        uint32_t count = 0;
        const int half = side / 2;
        for (int i = 0; i < 8; i++) {
            const int3 child = { start.x + (i & 1) * half, start.y + ((i >> 1) & 1) * half,
                start.z + (i >> 2) * half };
            count += vox_write_cells(file, children + i, bounds, child, half);
        }
        return count;
    }
    if (!tree->value) {
        return 0;
    }
    const int3 end = { int_min(start.x + side, bounds.x), int_min(start.y + side, bounds.y),
        int_min(start.z + side, bounds.z) };
    if (file && !ferror(file)) {
        for (int z = start.z; z < end.z; z++) {
            for (int y = start.y; y < end.y; y++) {
                for (int x = start.x; x < end.x; x++) {
                    const byte voxel[] = { x, bounds.z - 1 - z, y, tree->value };
                    if (fwrite(voxel, sizeof(voxel), 1, file) != 1) {
                        return 0;
                    }
                }
            }
        }
    }
    return (end.x - start.x) * (end.y - start.y) * (end.z - start.z);
}

byte write_vox(const char* path, const VoxelNode* tree, const ColorRGBs* palette, byte depth, int3 bounds) {
    if (!tree || !palette || depth > 8 || palette->length < 0 || palette->length > 255 ||
        (palette->length && !palette->value) || get_max_value_VoxelNode(tree) > palette->length) {
        return 0;
    }
    const int side = octree_size(depth);
    if (bounds.x <= 0 || bounds.y <= 0 || bounds.z <= 0 || bounds.x > side || bounds.y > side || bounds.z > side) {
        return 0;
    }
    const uint32_t count = vox_write_cells(NULL, tree, bounds, int3_zero, side);
    const uint32_t xyzi_bytes = 4 + 4 * count;
    FILE* file = fopen(path, "wb");
    if (!file) {
        return 0;
    }
    byte ok = fwrite(VOX_MAGIC, 4, 1, file) == 1 && vox_write_u32(file, VOX_SUPPORTED_VERSION) &&
        vox_write_chunk(file, VOX_MAIN, 0, 24 + 12 + xyzi_bytes + 12 + 1024) &&
        vox_write_chunk(file, VOX_FILE_SIZE, 12, 0) &&
        vox_write_u32(file, bounds.x) && vox_write_u32(file, bounds.z) && vox_write_u32(file, bounds.y) &&
        vox_write_chunk(file, VOX_FILE_XYZI, xyzi_bytes, 0) && vox_write_u32(file, count) &&
        vox_write_cells(file, tree, bounds, int3_zero, side) == count && !ferror(file) &&
        vox_write_chunk(file, VOX_FILE_RGBA, 1024, 0);
    for (int i = 0; i < 256 && ok; i++) {
        const color_rgb rgb = i < palette->length ? palette->value[i] : (color_rgb) { 0, 0, 0 };
        const byte rgba[] = { rgb.r, rgb.g, rgb.b, i < palette->length ? 255 : 0 };
        ok = fwrite(rgba, sizeof(rgba), 1, file) == 1;
    }
    return fclose(file) == 0 && ok;
}
