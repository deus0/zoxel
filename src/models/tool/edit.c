typedef enum {
    tool_byte, tool_byte3, tool_ushort, tool_int, tool_float, tool_color
} NodegraphPropertyType;

typedef struct {
    const char* name;
    entity component;
    NodegraphPropertyType type;
} NodegraphProperty;

#define nodegraph_tool_property_max 24

static const char* nodegraph_tool_type_name(NodegraphPropertyType type) {
    const char* names[] = { "byte", "byte3", "ushort", "int", "float", "rgba" };
    return names[type];
}

static byte2 nodegraph_tool_byte_range(entity component) {
    if (component == zox_id(NodeDepth)) return (byte2) { 1, 7 };
    if (component == zox_id(WfcAutoFeatures) || component == zox_id(WfcHierarchy)) return (byte2) { 0, 1 };
    if (component == zox_id(WfcFeatureScale)) return (byte2) { 1, 8 };
    if (component == zox_id(WfcHierarchyLevels)) return (byte2) { 1, wfc_hierarchy_max_levels };
    if (component == zox_id(WfcPatternScale)) return (byte2) { 2, 4 };
    if (component == zox_id(WfcFeatureStrength) || component == zox_id(WfcFeatureSensitivity) ||
        component == zox_id(WfcAnchorStrength) || component == zox_id(WfcVariationStrength) ||
        component == zox_id(WfcStructureStrength)) {
        return (byte2) { 0, 100 };
    }
    return (byte2) { 0, UINT8_MAX };
}

static int nodegraph_tool_properties(NodegraphProperty* properties) {
    const NodegraphProperty supported[] = {
        { "Shape3Position", zox_id(Shape3Position), tool_byte3 },
        { "Shape3Size", zox_id(Shape3Size), tool_byte3 },
        { "NodeVoxel", zox_id(NodeVoxel), tool_byte },
        { "NodeDepth", zox_id(NodeDepth), tool_byte },
        { "NodeThickness", zox_id(NodeThickness), tool_byte },
        { "NodeColors", zox_id(NodeColors), tool_byte },
        { "Count", zox_id(Count), tool_int },
        { "WfcRules", zox_id(WfcRules), tool_ushort },
        { "WfcAutoFeatures", zox_id(WfcAutoFeatures), tool_byte },
        { "WfcFeatureStrength", zox_id(WfcFeatureStrength), tool_byte },
        { "WfcFeatureScale", zox_id(WfcFeatureScale), tool_byte },
        { "WfcFeatureSensitivity", zox_id(WfcFeatureSensitivity), tool_byte },
        { "WfcAnchorStrength", zox_id(WfcAnchorStrength), tool_byte },
        { "WfcVariationStrength", zox_id(WfcVariationStrength), tool_byte },
        { "WfcHierarchy", zox_id(WfcHierarchy), tool_byte },
        { "WfcHierarchyLevels", zox_id(WfcHierarchyLevels), tool_byte },
        { "WfcPatternScale", zox_id(WfcPatternScale), tool_byte },
        { "WfcStructureStrength", zox_id(WfcStructureStrength), tool_byte },
        { "Color", zox_id(Color), tool_color },
        { "ColorValue", zox_id(ColorValue), tool_color },
        { "ByteValue", zox_id(ByteValue), tool_byte },
        { "Byte3Value", zox_id(Byte3Value), tool_byte3 },
        { "IntValue", zox_id(IntValue), tool_int },
        { "FloatValue", zox_id(FloatValue), tool_float },
    };
    memcpy(properties, supported, sizeof(supported));
    return sizeof(supported) / sizeof(*supported);
}

static byte nodegraph_tool_byte_list(const char* text, byte* values, int count) {
    for (int i = 0; i < count; i++) {
        char* end;
        errno = 0;
        const long value = strtol(text, &end, 10);
        if (errno || end == text || value < 0 || value > UINT8_MAX ||
            *end != (i + 1 < count ? ',' : '\0')) return 0;
        values[i] = value;
        text = end + 1;
    }
    return 1;
}

static byte nodegraph_tool_set(ecs* world, entity graph, char* edit) {
    char* selector = strchr(edit, ':');
    char* property = selector ? strchr(selector + 1, ':') : NULL;
    char* value = property ? strchr(property + 1, '=') : NULL;
    if (!value) return 0;
    *selector++ = *property++ = *value++ = 0;
    entity target = 0;
    if (!strcmp(edit, "node")) {
        char* end;
        long step = strtol(selector, &end, 10);
        if (*end || step < 1 || step > node_stack_max) return 0;
        target = zox_get_link(world, graph, NodeLink);
        while (--step && target) target = zox_get_link(world, target, NodeLink);
    } else if (!strcmp(edit, "var")) {
        target = find_node_variable(world, graph, selector);
    }
    if (!target) return 0;

    NodegraphProperty list[nodegraph_tool_property_max];
    const int count = nodegraph_tool_properties(list);
    for (int i = 0; i < count; i++) {
        const NodegraphProperty field = list[i];
        if (strcmp(field.name, property) || !zox_has_id(target, field.component)) continue;
        byte parts[4];
        if (field.type == tool_byte3 && nodegraph_tool_byte_list(value, parts, 3)) {
            const byte3 v = { parts[0], parts[1], parts[2] };
            ecs_set_id(world, target, field.component, sizeof(v), &v);
            return 1;
        }
        if (field.type == tool_color && nodegraph_tool_byte_list(value, parts, 4)) {
            const color v = { parts[0], parts[1], parts[2], parts[3] };
            ecs_set_id(world, target, field.component, sizeof(v), &v);
            return 1;
        }
        double parsed;
        if (!parse_arg_number(value, &parsed)) return 0;
        if (field.type == tool_float && fabs(parsed) <= FLT_MAX) {
            const float v = parsed;
            ecs_set_id(world, target, field.component, sizeof(v), &v);
            return 1;
        }
        if (trunc(parsed) != parsed) return 0;
        if (field.type == tool_byte) {
            const byte2 range = nodegraph_tool_byte_range(field.component);
            if (parsed < range.x || parsed > range.y) return 0;
            const byte v = parsed;
            ecs_set_id(world, target, field.component, sizeof(v), &v);
            return 1;
        }
        if (field.type == tool_ushort && parsed >= 0 && parsed <= USHRT_MAX) {
            const ushort v = parsed;
            ecs_set_id(world, target, field.component, sizeof(v), &v);
            return 1;
        }
        if (field.type == tool_int && parsed >= INT_MIN && parsed <= INT_MAX) {
            const int v = parsed;
            ecs_set_id(world, target, field.component, sizeof(v), &v);
            return 1;
        }
    }
    return 0;
}

// Bound the reader to the declared octree depth before using the shared loader.
static byte nodegraph_tool_check_tree(FILE* file, byte depth, byte colors) {
    const int value = fgetc(file);
    const int children = fgetc(file);
    if (value < 0 || value > colors || (children != 0 && children != 1) || (children && !depth)) {
        return 0;
    }
    for (int i = 0; children && i < 8; i++) {
        if (!nodegraph_tool_check_tree(file, depth - 1, colors)) return 0;
    }
    return 1;
}

static entity nodegraph_tool_read_model(ecs* world, const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) return 0;
    byte header[10];
    if (fread(header, 1, sizeof(header), file) != sizeof(header) ||
        memcmp(header, "ZVOX\1", 5) || !header[5] || header[5] > 7) {
        fclose(file);
        return 0;
    }
    const int side = octree_size(header[5]);
    const int3 size = { header[6], header[7], header[8] };
    const byte colors = header[9];
    color_rgb palette[UINT8_MAX];
    if (!size.x || !size.y || !size.z || size.x > side || size.y > side || size.z > side ||
        fread(palette, sizeof(*palette), colors, file) != colors ||
        !nodegraph_tool_check_tree(file, header[5], colors) || fgetc(file) != EOF || ferror(file) ||
        fseek(file, sizeof(header) + colors * sizeof(*palette), SEEK_SET)) {
        fclose(file);
        return 0;
    }
    const entity asset = zox_ins(world, prefab_vox_data);
    zox_setv(asset, NodeDepth, header[5]);
    zox_setv(asset, ChunkSize, size);
    ColorRGBs* stored = zox_getm(asset, ColorRGBs);
    resize_ColorRGBs(stored, colors);
    if (colors) memcpy(stored->value, palette, colors * sizeof(*palette));
    const byte loaded = load_voxel_node(world, file, zox_getm(asset, VoxelNode));
    fclose(file);
    if (!loaded) {
        zox_delete(asset);
        return 0;
    }
    initialize_voxel_lock(world, asset);
    return asset;
}

static byte nodegraph_tool_bind(ecs* world, entity graph, char* binding) {
    char* path = strchr(binding, '=');
    if (!path) return 0;
    *path++ = 0;
    const entity variable = find_node_variable(world, graph, binding);
    const char* extension = strrchr(path, '.');
    if (!variable || !extension) return 0;
    entity asset = 0;
    if (!strcmp(extension, ".vox")) {
        vox_file vox = { 0 };
        const byte loaded = read_vox(path, &vox) == EXIT_SUCCESS;
        const int3 size = loaded && is_vox_valid(&vox) ? vox.chunks[0].size.xyz : int3_zero;
        if (size.x > 0 && size.y > 0 && size.z > 0 && size.x <= 128 && size.y <= 128 && size.z <= 128 &&
            pick_node_depth(size) >= 1) {
            asset = zox_ins(world, prefab_vox_data);
            set_vox_file(world, asset, &vox, 0, vox_model_scale);
            initialize_voxel_lock(world, asset);
        }
        dispose_vox_file(&vox);
    } else if (!strcmp(extension, ".zvox")) {
        asset = nodegraph_tool_read_model(world, path);
    } else if (!strcmp(extension, ".graph")) {
        asset = load_nodegraph(world, 0, path);
        if (asset && !zox_has(asset, Shape3)) {
            zox_delete(asset);
            asset = 0;
        }
    }
    if (!asset) return 0;
    zox_link(world, variable, ValueLink, asset);
    return 1;
}
