typedef enum {
    tool_byte, tool_byte3, tool_ushort, tool_int, tool_float, tool_color, tool_float6
} NodegraphPropertyType;

typedef struct {
    const char* name;
    entity component;
    NodegraphPropertyType type;
} NodegraphProperty;

// Keep fields compact while preserving every representable float on submit.
void nodegraph_format_floats(char* text, size_t size, const float* values, int count) {
    size_t offset = 0;
    if (!size) {
        return;
    }
    text[0] = 0;
    for (int i = 0; i < count && offset < size - 1; i++) {
        char value[32];
        for (int precision = 1; precision <= 9; precision++) {
            snprintf(value, sizeof(value), "%.*g", precision, values[i]);
            if (strtof(value, NULL) == values[i]) {
                break;
            }
        }
        const int length = snprintf(text + offset, size - offset, "%s%s", i ? " " : "", value);
        offset += int_min(length, size - offset - 1);
    }
}

static byte nodegraph_tool_byte_list(const char* text, byte* values, int count) {
    for (int i = 0; i < count; i++) {
        char* end;
        errno = 0;
        const long value = strtol(text, &end, 10);
        if (errno || end == text || value < 0 || value > UINT8_MAX ||
            (i + 1 < count ? (*end != ',' && !isspace((unsigned char) *end)) : *end != '\0')) return 0;
        values[i] = value;
        text = *end == ',' ? end + 1 : end;
    }
    return 1;
}

static byte nodegraph_property_store(ecs* world, entity target, entity component, size_t size, const void* value) {
    const void* old = zox_get_id(target, component);
    if (!old) {
        return 0;
    }
    if (!memcmp(old, value, size)) {
        return 1;
    }
    zox_set_id_bytes(target, component, size, value);
    return 2;
}

byte nodegraph_set_property_value(ecs* world, entity target, NodegraphProperty field, const char* value,
    byte2 (*byte_range)(entity))
{
    byte parts[4];
    if (field.type == tool_byte3 && nodegraph_tool_byte_list(value, parts, 3)) {
        const byte3 v = { parts[0], parts[1], parts[2] };
        return nodegraph_property_store(world, target, field.component, sizeof(v), &v);
    }
    if (field.type == tool_color && nodegraph_tool_byte_list(value, parts, 4)) {
        const color v = { parts[0], parts[1], parts[2], parts[3] };
        return nodegraph_property_store(world, target, field.component, sizeof(v), &v);
    }
    if (field.type == tool_float6) {
        float entries[6];
        for (int i = 0; i < 6; i++) {
            char* end;
            errno = 0;
            entries[i] = strtof(value, &end);
            if (errno || end == value || !isfinite(entries[i]) ||
                (i < 5 ? (*end != ',' && !isspace((unsigned char) *end)) : *end != '\0')) {
                return 0;
            }
            value = *end == ',' ? end + 1 : end;
        }
        if (entries[0] > entries[1] || entries[2] > entries[3] || entries[4] > entries[5]) {
            return 0;
        }
        const float6 v = { entries[0], entries[1], entries[2], entries[3], entries[4], entries[5] };
        return nodegraph_property_store(world, target, field.component, sizeof(v), &v);
    }
    double parsed;
    if (!parse_arg_number(value, &parsed)) return 0;
    if (field.type == tool_float && fabs(parsed) <= FLT_MAX) {
        const float v = parsed;
        return nodegraph_property_store(world, target, field.component, sizeof(v), &v);
    }
    if (trunc(parsed) != parsed) return 0;
    if (field.type == tool_byte) {
        const byte2 range = byte_range ? byte_range(field.component) : (byte2) { 0, UINT8_MAX };
        if (parsed < range.x || parsed > range.y) return 0;
        const byte v = parsed;
        return nodegraph_property_store(world, target, field.component, sizeof(v), &v);
    }
    if (field.type == tool_ushort && parsed >= 0 && parsed <= USHRT_MAX) {
        const ushort v = parsed;
        return nodegraph_property_store(world, target, field.component, sizeof(v), &v);
    }
    if (field.type == tool_int && parsed >= INT_MIN && parsed <= INT_MAX) {
        const int v = parsed;
        return nodegraph_property_store(world, target, field.component, sizeof(v), &v);
    }
    return 0;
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
