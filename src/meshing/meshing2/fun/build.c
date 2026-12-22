static byte tile_mesh2_visible(byte index, const TilemapUVs* atlas) {
    return index && index < atlas->length && atlas->value[index].x >= 0;
}

static int tile_mesh2_count(const TileNode* node, const TilemapUVs* atlas) {
    const TileNode* children = node->ptr;
    if (!children) {
        return tile_mesh2_visible(node->value, atlas);
    }
    int count = 0;
    for (int i = 0; i < 4; i++) {
        count += tile_mesh2_count(children + i, atlas);
    }
    return count;
}

static void tile_mesh2_emit(const TileNode* node, const TilemapUVs* atlas, int x, int y, int length,
    float2* vertices, float2* uvs, int* indices, int* quad)
{
    const TileNode* children = node->ptr;
    if (children) {
        const int half = length / 2;
        for (int i = 0; i < 4; i++) {
            tile_mesh2_emit(children + i, atlas, x + (i & 1) * half, y + (i >> 1) * half, half,
                vertices, uvs, indices, quad);
        }
        return;
    }
    if (!tile_mesh2_visible(node->value, atlas)) {
        return;
    }
    const int first = *quad * 4;
    vertices[first] = (float2) { x, y };
    vertices[first + 1] = (float2) { x + length, y };
    vertices[first + 2] = (float2) { x + length, y + length };
    vertices[first + 3] = (float2) { x, y + length };
    for (int i = 0; i < 4; i++) {
        uvs[first + i] = atlas->value[node->value];
    }
    static const int corners[] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; i++) {
        indices[*quad * 6 + i] = first + corners[i];
    }
    (*quad)++;
}

// Integer tile coordinates let the shader repeat the atlas cell across each leaf.
void build_tile_mesh2(const TileNode* root, const TilemapUVs* atlas,
    MeshVertices2D* vertices, MeshUVs* uvs, MeshIndicies* indices)
{
    const int count = tile_mesh2_count(root, atlas);
    resize_MeshVertices2D(vertices, 4 * count);
    resize_MeshUVs(uvs, 4 * count);
    resize_MeshIndicies(indices, 6 * count);
    int quad = 0;
    tile_mesh2_emit(root, atlas, 0, 0, chunk2_length, vertices->value, uvs->value, indices->value, &quad);
}
