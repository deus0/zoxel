typedef enum {
    tool_byte, tool_byte3, tool_ushort, tool_int, tool_float, tool_color
} NodegraphPropertyType;

typedef struct {
    const char* name;
    entity component;
    NodegraphPropertyType type;
} NodegraphProperty;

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
        byte parts[4];
        if (field.type == tool_byte3 && nodegraph_tool_byte_list(value, parts, 3)) {
            const byte3 v = { parts[0], parts[1], parts[2] };
            zox_set_id_bytes(target, field.component, sizeof(v), &v);
            return 1;
        }
        if (field.type == tool_color && nodegraph_tool_byte_list(value, parts, 4)) {
            const color v = { parts[0], parts[1], parts[2], parts[3] };
            zox_set_id_bytes(target, field.component, sizeof(v), &v);
            return 1;
        }
        double parsed;
        if (!parse_arg_number(value, &parsed)) return 0;
        if (field.type == tool_float && fabs(parsed) <= FLT_MAX) {
            const float v = parsed;
            zox_set_id_bytes(target, field.component, sizeof(v), &v);
            return 1;
        }
        if (trunc(parsed) != parsed) return 0;
        if (field.type == tool_byte) {
            const byte2 range = byte_range ? byte_range(field.component) : (byte2) { 0, UINT8_MAX };
            if (parsed < range.x || parsed > range.y) return 0;
            const byte v = parsed;
            zox_set_id_bytes(target, field.component, sizeof(v), &v);
            return 1;
        }
        if (field.type == tool_ushort && parsed >= 0 && parsed <= USHRT_MAX) {
            const ushort v = parsed;
            zox_set_id_bytes(target, field.component, sizeof(v), &v);
            return 1;
        }
        if (field.type == tool_int && parsed >= INT_MIN && parsed <= INT_MAX) {
            const int v = parsed;
            zox_set_id_bytes(target, field.component, sizeof(v), &v);
            return 1;
        }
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
