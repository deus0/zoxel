#define nodegraph_tool_property_max 26

static const char* nodegraph_tool_type_name(NodegraphPropertyType type) {
    const char* names[] = { "byte", "byte3", "ushort", "int", "float", "rgba", "float6" };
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
        { "ModelRatio", zox_id(ModelRatio), tool_float6 },
        { "ColorHSV", zox_id(ColorHSV), tool_float6 },
    };
    memcpy(properties, supported, sizeof(supported));
    return sizeof(supported) / sizeof(*supported);
}

typedef void (*model_nodegraph_property_row)(entity, const char*, const char*, byte, void*);

// These are component-backed model settings. Reporting them for the graph UI
// leaves serialized components and the stack's input bindings as they are.
void model_nodegraph_property_rows(ecs* world, entity node, model_nodegraph_property_row emit, void* context) {
    NodegraphProperty fields[nodegraph_tool_property_max];
    const int count = nodegraph_tool_properties(fields);
    char value[160];
    for (int i = 0; i < count; i++) {
        const NodegraphProperty field = fields[i];
        const void* data = zox_get_id(node, field.component);
        if (!data) {
            continue;
        }
        switch (field.type) {
            case tool_byte: snprintf(value, sizeof(value), "%u", *(const byte*) data); break;
            case tool_ushort: snprintf(value, sizeof(value), "%u", *(const ushort*) data); break;
            case tool_int: snprintf(value, sizeof(value), "%d", *(const int*) data); break;
            case tool_float: nodegraph_format_floats(value, sizeof(value), data, 1); break;
            case tool_byte3: {
                const byte3 v = *(const byte3*) data;
                snprintf(value, sizeof(value), "%u %u %u", v.x, v.y, v.z);
                break;
            }
            case tool_color: {
                const color v = *(const color*) data;
                snprintf(value, sizeof(value), "%u %u %u %u", v.r, v.g, v.b, v.a);
                break;
            }
            case tool_float6: {
                const float6 v = *(const float6*) data;
                const float entries[] = { v.x, v.y, v.z, v.w, v.u, v.v };
                nodegraph_format_floats(value, sizeof(value), entries, 6);
                break;
            }
        }
        emit(field.component, field.name, value,
            field.type == tool_byte && nodegraph_tool_byte_range(field.component).y == 1, context);
    }
}

byte model_nodegraph_edit_property(ecs* world, entity node, entity component, const char* text) {
    NodegraphProperty fields[nodegraph_tool_property_max];
    const int count = nodegraph_tool_properties(fields);
    for (int i = 0; i < count; i++) {
        if (fields[i].component == component) {
            return nodegraph_set_property_value(world, node, fields[i], text, nodegraph_tool_byte_range);
        }
    }
    return 0;
}

const char* const* model_nodegraph_pin_options(ecs* world, entity pin, byte* count) {
    static const char* const modes[] = { [wfc2_blend] = "Blend", [wfc2_shaped] = "Shaped" };
    if (zox_has(pin, PinWfcMode)) {
        *count = sizeof(modes) / sizeof(*modes);
        return modes;
    }
    *count = 0;
    return NULL;
}

static byte nodegraph_tool_set(ecs* world, entity graph, char* edit) {
    NodegraphProperty list[nodegraph_tool_property_max];
    const int count = nodegraph_tool_properties(list);
    return nodegraph_tool_set_property(world, graph, edit, list, count, nodegraph_tool_byte_range);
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

byte model_tool_bind(ecs* world, entity graph, char* binding) {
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
