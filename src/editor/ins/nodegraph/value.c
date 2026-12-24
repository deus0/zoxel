// a variable's or a pin's value as text ("" for none: a reference), as its field reads it back (nodegraph_variable_parse)
static void nodegraph_variable_value(ecs* world, entity variable, char* text, uint size) {
    NodegraphProperty value;
    text[0] = 0;
    if (nodegraph_value_property(world, variable, &value)) {
        nodegraph_format_property(value.type, zox_get_id(variable, value.component), text, size);
    }
}

// 0 if text isn't its value's type, 1 already that, 2 changed
byte nodegraph_variable_parse(ecs* world, entity variable, const char* text) {
    NodegraphProperty value;
    return nodegraph_value_property(world, variable, &value) ?
        nodegraph_set_property_value(world, variable, value, text, NULL) : 0;
}

// a variable's row: its name and value
static void nodegraph_variable_label(ecs* world, entity variable, char* text, uint size) {
    char value[64];
    nodegraph_variable_value(world, variable, value, sizeof(value));
    const char* name = zox_has(variable, ZoxName) ? zox_getv(variable, ZoxName) : "?";
    const entity asset = zox_get_link(world, variable, ValueLink);
    if (value[0]) {
        snprintf(text, size, "%s: %s", name, value);
    } else if (zox_valid(asset)) {
        if (zox_has(asset, ZoxName)) {
            get_editor_entity_label(world, asset, value, sizeof(value));
        } else {
            snprintf(value, sizeof(value), "%s", zox_has(asset, VoxelNode) ? "Voxels" :
                (zox_has(asset, Shape3) || zox_has(asset, Shape2)) ? "Shape" : "Reference");
        }
        snprintf(text, size, "%s: %s", name, value);
    } else {
        snprintf(text, size, "%s", name);
    }
}

typedef struct {
    const char* type;
    color tint;
    entity source;
    byte editable;
} NodegraphPinInfo;

static NodegraphPinInfo nodegraph_pin_info(ecs* world, entity pin) {
    const entity source = zox_get_link(world, pin, VariableLink);
    const entity value = source ? source : pin;
    const byte input = zox_has(pin, NodeInput);
    const entity asset = zox_get_link(world, value, ValueLink);
    const byte editable = input && !source && !asset;
    if (zox_has(value, ColorValue)) {
        return (NodegraphPinInfo) { "RGBA", { 235, 145, 200, 255 }, source, editable };
    }
    if (zox_has(value, Int3Value) || zox_has(value, Byte3Value) || zox_has(value, Float3Value)) {
        return (NodegraphPinInfo) { "Vec3", { 174, 149, 248, 255 }, source, editable };
    }
    if (zox_has(value, PinSound)) {
        return (NodegraphPinInfo) { "Sound", { 130, 205, 245, 255 }, source, 0 };
    }
    if (zox_has(value, FloatValue)) {
        return (NodegraphPinInfo) { "Float", { 109, 220, 175, 255 }, source, editable };
    }
    if (zox_has(value, ByteValue) || zox_has(value, IntValue)) {
        return (NodegraphPinInfo) { "Int", { 112, 188, 247, 255 }, source, editable };
    }
    const entity parent = zox_has(pin, NodeVariable) ? zox_get_parent(world, pin) : 0;
    if (zox_has(pin, PinTexture) || (asset && zox_has(asset, TextureData)) ||
        (parent && zox_has(parent, TextureGraph) && find_node_variable(world, parent, node_graph_target) == pin)) {
        return (NodegraphPinInfo) { "Texture", { 245, 192, 110, 255 }, source, 0 };
    }
    if (zox_has(pin, PinSource) || zox_has(pin, PinDetail) || (asset && zox_has(asset, VoxelNode))) {
        return (NodegraphPinInfo) { "Voxels", { 222, 146, 127, 255 }, source, 0 };
    }
    if (zox_has(pin, PinShape) || zox_has(pin, PinCutout) || zox_has(pin, PinWfcContain) || zox_has(pin, PinWfcFill) ||
        (asset && (zox_has(asset, Shape3) || zox_has(asset, Shape2)))) {
        return (NodegraphPinInfo) { "Shape", { 238, 171, 104, 255 }, source, 0 };
    }
    return (NodegraphPinInfo) { asset ? "Ref" : NULL, { 155, 162, 183, 255 }, source, 0 };
}

static void nodegraph_step_label(ecs* world, entity node, char* label, uint size);

// a pin's type after its name, none if they're the same
static const char* nodegraph_pin_type(NodegraphPinInfo info, const char* name) {
    return info.type && strcmp(info.type, name) ? info.type : NULL;
}

static void nodegraph_pin_label(ecs* world, entity pin, NodegraphPinInfo info, char* label, uint size) {
    char name[80], value[80];
    get_editor_entity_label(world, pin, name, sizeof(name));
    if (info.source && zox_has(info.source, NodeOutput)) {
        nodegraph_step_label(world, zox_get_parent(world, info.source), value, sizeof(value));
    } else if (info.source) {
        get_editor_entity_label(world, info.source, value, sizeof(value));
    } else {
        nodegraph_variable_value(world, pin, value, sizeof(value));
    }
    const char* type = nodegraph_pin_type(info, name);
    snprintf(label, size, "%s%s%s%s%s", name, type ? " / " : "", type ? type : "",
        value[0] ? (info.source ? " <- " : " = ") : "", value);
}

static void nodegraph_pin_caption(ecs* world, entity pin, NodegraphPinInfo info, char* label, uint size) {
    char name[80];
    get_editor_entity_label(world, pin, name, sizeof(name));
    const char* type = nodegraph_pin_type(info, name);
    snprintf(label, size, "%s%s%s", name, type ? " / " : "", type ? type : "");
}

static const char* const* nodegraph_value_options(ecs* world, entity target, byte* count) {
    const char* const* options = model_nodegraph_pin_options(world, target, count);
    if (!options && zox_has(target, NodeVariable)) {
        entity_array_d* inputs = zox_each_collect(world, ecs_pair(zox_id(VariableLink), target));
        for (size_t i = 0; !options && i < inputs->size; i++) {
            options = model_nodegraph_pin_options(world, inputs->data[i], count);
        }
        dispose_entity_array_d(inputs);
    }
    return options;
}

static void nodegraph_step_label(ecs* world, entity node, char* label, uint size) {
    if (zox_has(node, ZoxName)) {
        get_editor_entity_label(world, node, label, size);
        return;
    }
    const struct { entity tag; const char* name; } kinds[] = {
        { zox_id(FillNode), "fill" }, { zox_id(FillShape2Node), "fill shape" },
        { zox_id(NoiseNode), "noise" }, { zox_id(VaryNode), "vary" }, { zox_id(BorderNode), "border" },
        { zox_id(BevelNode), "bevel" }, { zox_id(OutlineNode), "outline" },
        { zox_id(GradientNode), "gradient" },
        { zox_id(WaterNode), "water" }, { zox_id(TextureOutputNode), "output" },
    };
    for (uint i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        if (zox_has_id(node, kinds[i].tag)) {
            snprintf(label, size, "%s", kinds[i].name);
            return;
        }
    }
    get_editor_entity_label(world, node, label, size);
}

static byte nodegraph_edit_value(ecs* world, entity target, const char* text) {
    if (!zox_valid(target) || (zox_has(target, NodeInput) && !nodegraph_pin_info(world, target).editable) ||
        nodegraph_variable_parse(world, target, text) != 2) {
        return 0;
    }
    node_graph_edited(world, target);
    return 1;
}
