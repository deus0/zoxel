// Node values as text: one table of kinds for the editor's fields, a node's properties and the command line's edits
typedef enum {
    tool_byte, tool_byte3, tool_ushort, tool_int, tool_int3, tool_float, tool_float3, tool_color, tool_float6
} NodegraphPropertyType;

typedef enum { tool_bytes, tool_ushorts, tool_ints, tool_floats } NodegraphEntryType;

typedef struct {
    const char* name;
    byte count;
    NodegraphEntryType entry;
    double low, high;
} NodegraphPropertyKind;

#define nodegraph_property_entries 6
typedef union {
    byte bytes[nodegraph_property_entries];
    ushort ushorts[nodegraph_property_entries];
    int ints[nodegraph_property_entries];
    float floats[nodegraph_property_entries];
} NodegraphEntries;

static const NodegraphPropertyKind nodegraph_property_kinds[] = {
    [tool_byte] = { "byte", 1, tool_bytes, 0, UINT8_MAX },
    [tool_byte3] = { "byte3", 3, tool_bytes, 0, UINT8_MAX },
    [tool_ushort] = { "ushort", 1, tool_ushorts, 0, USHRT_MAX },
    [tool_int] = { "int", 1, tool_ints, INT_MIN, INT_MAX },
    [tool_int3] = { "int3", 3, tool_ints, INT_MIN, INT_MAX },
    [tool_float] = { "float", 1, tool_floats, -FLT_MAX, FLT_MAX },
    [tool_float3] = { "float3", 3, tool_floats, -FLT_MAX, FLT_MAX },
    [tool_color] = { "rgba", 4, tool_bytes, 0, UINT8_MAX },
    [tool_float6] = { "float6", 6, tool_floats, -FLT_MAX, FLT_MAX },
};

typedef struct {
    const char* name;
    entity component;
    NodegraphPropertyType type;
} NodegraphProperty;

// the value component a pin or a variable has, 0 if none (a reference)
byte nodegraph_value_property(ecs* world, entity e, NodegraphProperty* property) {
    const NodegraphProperty values[] = {
        { "ByteValue", zox_id(ByteValue), tool_byte },
        { "IntValue", zox_id(IntValue), tool_int },
        { "FloatValue", zox_id(FloatValue), tool_float },
        { "Byte3Value", zox_id(Byte3Value), tool_byte3 },
        { "Int3Value", zox_id(Int3Value), tool_int3 },
        { "Float3Value", zox_id(Float3Value), tool_float3 },
        { "ColorValue", zox_id(ColorValue), tool_color },
    };
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); i++) {
        if (zox_has_id(e, values[i].component)) {
            *property = values[i];
            return 1;
        }
    }
    return 0;
}

// its entries with a space between, a float as short as reads back the same
void nodegraph_format_property(NodegraphPropertyType type, const void* data, char* text, size_t size) {
    const NodegraphPropertyKind kind = nodegraph_property_kinds[type];
    size_t offset = 0;
    text[0] = 0;
    for (int i = 0; i < kind.count && offset < size; i++) {
        char value[32];
        switch (kind.entry) {
            case tool_bytes: snprintf(value, sizeof(value), "%u", ((const byte*) data)[i]); break;
            case tool_ushorts: snprintf(value, sizeof(value), "%u", ((const ushort*) data)[i]); break;
            case tool_ints: snprintf(value, sizeof(value), "%i", ((const int*) data)[i]); break;
            case tool_floats: {
                const float entry = ((const float*) data)[i];
                for (int precision = 1; precision <= 9; precision++) {
                    snprintf(value, sizeof(value), "%.*g", precision, entry);
                    if (strtof(value, NULL) == entry) {
                        break;
                    }
                }
                break;
            }
        }
        offset += snprintf(text + offset, size - offset, "%s%s", i ? " " : "", value);
    }
}

// count numbers with a space or a comma between, 0 unless the whole text is them and each is in range
byte nodegraph_parse_values(const char* text, double* values, int count, double low, double high, byte integral) {
    for (int i = 0; i < count; i++) {
        char* end;
        values[i] = integral ? strtod(text, &end) : strtof(text, &end);
        if (end == text || !isfinite(values[i]) || values[i] < low || values[i] > high ||
            (integral && trunc(values[i]) != values[i]) ||
            (*end && !isspace((unsigned char) *end) && !(*end == ',' && i + 1 < count))) {
            return 0;
        }
        text = end + (*end == ',');
    }
    while (isspace((unsigned char) *text)) {
        text++;
    }
    return !*text;
}

// target's field set from text: 0 invalid, 1 already that, 2 changed
byte nodegraph_set_property_value(ecs* world, entity target, NodegraphProperty field, const char* text,
    byte2 (*byte_range)(entity))
{
    const NodegraphPropertyKind kind = nodegraph_property_kinds[field.type];
    const byte2 range = byte_range && field.type == tool_byte ? byte_range(field.component) : (byte2) { 0, UINT8_MAX };
    const byte bytes = kind.entry == tool_bytes;
    double v[nodegraph_property_entries];
    const void* old = zox_get_id(target, field.component);
    if (!old || !nodegraph_parse_values(text, v, kind.count, bytes ? range.x : kind.low, bytes ? range.y : kind.high,
        kind.entry != tool_floats)) {
        return 0;
    }
    // lows and highs in pairs
    if (field.type == tool_float6 && (v[0] > v[1] || v[2] > v[3] || v[4] > v[5])) {
        return 0;
    }
    NodegraphEntries entries;
    size_t size = 0;
    for (int i = 0; i < kind.count; i++) {
        switch (kind.entry) {
            case tool_bytes: entries.bytes[i] = v[i]; size += sizeof(byte); break;
            case tool_ushorts: entries.ushorts[i] = v[i]; size += sizeof(ushort); break;
            case tool_ints: entries.ints[i] = v[i]; size += sizeof(int); break;
            case tool_floats: entries.floats[i] = v[i]; size += sizeof(float); break;
        }
    }
    if (!memcmp(old, &entries, size)) {
        return 1;
    }
    zox_set_id_bytes(target, field.component, size, &entries);
    return 2;
}

byte nodegraph_tool_set_property(ecs* world, entity graph, char* edit, const NodegraphProperty* list, int count, byte2 (*byte_range)(entity)) {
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

    for (int i = 0; i < count; i++) {
        const NodegraphProperty field = list[i];
        if (strcmp(field.name, property) || !zox_has_id(target, field.component)) continue;
        return nodegraph_set_property_value(world, target, field, value, byte_range) != 0;
    }
    return 0;
}

byte nodegraph_tool_edits(ecs* world, NodegraphToolRun* run, byte (*set)(ecs*, entity, char*), byte (*bind)(ecs*, entity, char*)) {
    FILE* request = fopen(run->request, "r");
    if (!request) return 0;
    char line[8192];
    for (int i = 0; i < 8; i++) {
        if (!nodegraph_tool_line(request, line, sizeof(line))) {
            fclose(request);
            return 0;
        }
    }
    while (fgets(line, sizeof(line), request)) {
        char* newline = strchr(line, '\n');
        if (!newline) {
            fclose(request);
            return 0;
        }
        *newline = 0;
        char edit[sizeof(line)];
        memcpy(edit, line, (size_t) (newline - line) + 1);
        byte ok;
        if (!strncmp(line, "set ", 4)) {
            ok = set && set(world, run->graph, edit + 4);
        } else if (!strncmp(line, "bind ", 5)) {
            ok = bind && bind(world, run->graph, edit + 5);
        } else {
            ok = 0;
        }
        if (!ok) {
            zox_loge("[nodegraph] invalid edit or binding [%s]", line);
            fclose(request);
            return 0;
        }
    }
    const byte read = !ferror(request);
    return fclose(request) == 0 && read;
}
