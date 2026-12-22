// Saving a graph: a text file of the graph and everything under it (its nodes, their pins and the shapes they own,
//  its variables), so any module's nodes save with no code of their own
//  - each entity: its prefab (is, its name without the id its spawn appended), parent (by its place in the file), name, tags (add), plain data components (set,
//    their bytes in hex: any component with no hooks, so every node's data) and links to the others (link, by place)
//  - not saved: links out of the graph (a wfc node's source model), components with hooks (arrays, logged), its stack, its flecs
//    names (a loaded one gets new ones); bytes as this machine lays them out
static void nodegraph_save_gather(ecs* world, entity e, entity_array_d* list) {
    if (zox_has(e, NodeSnapshot) || zox_has(e, NodeRun)) {
        return;
    }
    entity_array_d_add(list, e);
    iter children = zox_children(world, e);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            nodegraph_save_gather(world, children.entities[i], list);
        }
    }
}

// a prefab's name without the entity id its spawn appended (prefab_node_model_3157: prefab_node_model), the same in
//  every build and run
static size_t nodegraph_prefab_stem(const char* name) {
    const char* end = strrchr(name, '_');
    return end && end[1] && strspn(end + 1, "0123456789") == strlen(end + 1) ?
        (size_t) (end - name) : strlen(name);
}

// the prefab named stem (as saved), its id whatever this run gave it
static entity nodegraph_prefab_find(ecs* world, const char* stem) {
    ecs_iter_t it = ecs_each_id(world, EcsPrefab);
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            const char* name = ecs_get_name(world, it.entities[i]);
            const size_t length = name ? nodegraph_prefab_stem(name) : 0;
            if (length && strlen(stem) == length && !strncmp(name, stem, length)) {
                const entity prefab = it.entities[i];
                ecs_iter_fini(&it);
                return prefab;
            }
        }
    }
    return 0;
}

// a component whose bytes are all of it: copied and saved as they are
static byte nodegraph_plain_data(const ecs_type_info_t* info) {
    return !info->hooks.ctor && !info->hooks.copy && !info->hooks.dtor;
}

static byte nodegraph_transient_id(entity id) {
    return id == zox_id(GraphStack) || id == zox_id(Generating) || id == zox_id(Dirty) ||
        id == zox_id(Begin) || id == zox_id(End) || id == zox_id(Exit) || id == zox_id(NodeStart) ||
        id == zox_id(NodeBegin) || id == zox_id(NodeEnd) || id == zox_id(NodeExit) || id == zox_id(ProcessStart) ||
        id == zox_id(NodeGraphQueued) || id == zox_id(NodeGraphRerun) || id == zox_id(StackSnapshots) ||
        id == zox_id(CurrentNodeLink) || id == zox_id(NextNodeLink) || id == zox_id(ProcessLink) ||
        id == zox_id(NodeProcessLink) || id == zox_id(SnapshotOfLink) || id == zox_id(NodePreviewOriginalLink);
}

// Preview runs own a stable copy of the authored tree. Unlike the file format,
// a copy in this world can keep its external asset links.
entity clone_nodegraph_for_preview(ecs* world, entity graph, entity holder) {
    entity_array_d* originals = create_entity_array_d(initial_dynamic_array_size);
    nodegraph_save_gather(world, graph, originals);
    entity_array_d* copies = create_entity_array_d(initial_dynamic_array_size);
    for (size_t i = 0; i < originals->size; i++) {
        entity_array_d_add(copies, zox_new());
    }
    entity_array_d* links = zox_each_collect(world, EcsDontFragment);
    for (size_t i = 0; i < originals->size; i++) {
        const entity source = originals->data[i], copy = copies->data[i];
        const int parent = i ? entity_array_d_index(originals, zox_get_parent(world, source)) : -1;
        zox_set_parent_non_fragment(world, copy, parent >= 0 ? copies->data[parent] : holder);
        const entity prefab = ecs_get_target(world, source, EcsIsA, 0);
        if (prefab) {
            ecs_add_pair(world, copy, EcsIsA, prefab);
        }
        const ecs_type_t* type = ecs_get_type(world, source);
        for (int j = 0; type && j < type->count; j++) {
            const ecs_id_t id = type->array[j];
            if (ecs_id_is_pair(id) || id == ecs_id(EcsParent) || id == EcsPrefab || nodegraph_transient_id(id)) {
                continue;
            }
            const ecs_type_info_t* info = ecs_get_type_info(world, id);
            if (!info || !info->size) {
                ecs_add_id(world, copy, id);
            } else if (nodegraph_plain_data(info)) {
                ecs_set_id(world, copy, id, info->size, ecs_get_id(world, source, id));
            } else {
                zox_logw("[clone_nodegraph_for_preview] [%s] isn't plain data, not in the preview", ecs_get_name(world, id));
            }
        }
        for (size_t j = 0; j < links->size; j++) {
            const entity relation = links->data[j];
            if (!nodegraph_transient_id(relation)) {
                for (int k = 0; ; k++) {
                    const entity target = ecs_get_target(world, source, relation, k);
                    if (!target) {
                        break;
                    }
                    const int place = entity_array_d_index(originals, target);
                    ecs_add_pair(world, copy, relation, place >= 0 ? copies->data[place] : target);
                }
            }
        }
        if (zox_has(source, Node)) {
            zox_link(world, copy, NodePreviewOriginalLink, source);
        }
    }
    const entity root = copies->data[0];
    dispose_entity_array_d(links);
    dispose_entity_array_d(copies);
    dispose_entity_array_d(originals);
    return root;
}

// writes graph to path, 1 if it did
byte save_nodegraph(ecs* world, entity graph, const char* path) {
    if (!zox_valid(graph)) {
        return 0;
    }
    entity_array_d* list = create_entity_array_d(initial_dynamic_array_size);
    nodegraph_save_gather(world, graph, list);
    for (size_t i = 0; i < list->size; i++) {
        const ZoxName* name = zox_get(list->data[i], ZoxName);
        if (name && strpbrk(name->value, "\r\n")) {
            zox_loge("[save_nodegraph] entity names must fit on one line");
            dispose_entity_array_d(list);
            return 0;
        }
    }
    FILE* file = fopen(path, "w");
    if (!file) {
        zox_loge("[save_nodegraph] can't write [%s]", path);
        dispose_entity_array_d(list);
        return 0;
    }
    entity_array_d* links = zox_each_collect(world, EcsDontFragment);
    for (size_t i = 0; i < list->size; i++) {
        const entity e = list->data[i];
        fprintf(file, "entity %zu\n", i);
        const int parent = i ? entity_array_d_index(list, zox_get_parent(world, e)) : -1;
        if (parent >= 0) {
            fprintf(file, "parent %i\n", parent);
        }
        if (zox_has(e, ZoxName)) {
            fprintf(file, "name %s\n", zox_get(e, ZoxName)->value);
        }
        // its own ids, then what it inherits (its prefab's: a prefab's name has a spawn number, another session's
        //  lookup can miss it, so a loaded one's whole without it)
        entity_array_d* ids = create_entity_array_d(initial_dynamic_array_size);
        for (entity from = e; from; from = ecs_get_target(world, from, EcsIsA, 0)) {
            const ecs_type_t* type = ecs_get_type(world, from);
            for (int j = 0; type && j < type->count; j++) {
                const ecs_id_t id = type->array[j];
                if ((from == e || (!ecs_id_is_pair(id) && id != EcsPrefab)) && !entity_array_d_has(ids, id)) {
                    entity_array_d_add(ids, id);
                }
            }
        }
        for (size_t j = 0; j < ids->size; j++) {
            const ecs_id_t id = ids->data[j];
            if (ecs_id_is_pair(id)) {
                if (ECS_PAIR_FIRST(id) == EcsIsA) {
                    const char* prefab = ecs_get_name(world, ecs_pair_second(world, id));
                    if (prefab) {
                        fprintf(file, "is %.*s\n", (int) nodegraph_prefab_stem(prefab), prefab);
                    }
                }
                continue;   // ChildOf (its parent), names
            }
            // its stack a cache of its nodes (fun/stack.c), compiled again as it runs
            if (id == zox_id(ZoxName) || id == ecs_id(EcsParent) || id == EcsPrefab || nodegraph_transient_id(id)) {
                continue;
            }
            char* name = ecs_get_path(world, id);
            const ecs_type_info_t* info = ecs_get_type_info(world, id);
            if (!info || !info->size) {
                fprintf(file, "add %s\n", name);
            } else if (nodegraph_plain_data(info)) {
                const byte* data = ecs_get_id(world, e, id);
                fprintf(file, "set %s ", name);
                for (int b = 0; b < info->size; b++) {
                    fprintf(file, "%02x", data[b]);
                }
                fprintf(file, "\n");
            } else {
                zox_logw("[save_nodegraph] [%s]'s [%s] isn't plain data, not saved", zox_getn(e), name);
            }
            ecs_os_free(name);
        }
        dispose_entity_array_d(ids);
        for (size_t l = 0; l < links->size; l++) {
            if (nodegraph_transient_id(links->data[l])) {
                continue;
            }
            for (int k = 0; ; k++) {
                const entity target = ecs_get_target(world, e, links->data[l], k);
                const int place = target ? entity_array_d_index(list, target) : -1;
                if (!target) {
                    break;
                }
                if (place >= 0) {
                    char* name = ecs_get_path(world, links->data[l]);
                    fprintf(file, "link %s %i\n", name, place);
                    ecs_os_free(name);
                }
            }
        }
    }
    dispose_entity_array_d(links);
    dispose_entity_array_d(list);
    const byte written = !ferror(file);
    return fclose(file) == 0 && written;
}

// Read a whole record on all supported platforms, including builds without getline.
static int nodegraph_read_line(FILE* file, char** line, size_t* capacity) {
    size_t used = 0;
    int c;
    while ((c = fgetc(file)) != EOF && c != '\n') {
        if (used + 1 == *capacity) {
            const size_t next = *capacity * 2;
            char* grown = next > *capacity ? realloc(*line, next) : NULL;
            if (!grown) {
                return -1;
            }
            *line = grown;
            *capacity = next;
        }
        (*line)[used++] = c;
    }
    if (ferror(file)) {
        return -1;
    }
    if (used && (*line)[used - 1] == '\r') {
        used--;
    }
    (*line)[used] = 0;
    return c != EOF || used;
}

static int nodegraph_read_index(const char* text) {
    char* end;
    errno = 0;
    const long value = strtol(text, &end, 10);
    return errno || end == text || *end || value < 0 || value > INT_MAX ? -1 : (int) value;
}

// reads a graph saved by save_nodegraph under parent, 0 if it couldn't
entity load_nodegraph(ecs* world, entity parent, const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        zox_loge("[load_nodegraph] can't read [%s]", path);
        return 0;
    }
    entity_array_d* list = create_entity_array_d(initial_dynamic_array_size);
    size_t capacity = 256;
    char* line = malloc(capacity);
    int read = line ? 1 : -1;
    // its entities first: links reach forward
    while (read > 0 && (read = nodegraph_read_line(file, &line, &capacity)) > 0) {
        if (!strncmp(line, "entity ", 7)) {
            const int index = nodegraph_read_index(line + 7);
            if (index < 0 || (size_t) index != list->size) {
                read = -1;
                break;
            }
            entity_array_d_add(list, zox_new());
        }
    }
    if (read >= 0) {
        read = fseek(file, 0, SEEK_SET) == 0 ? 1 : -1;
    }
    entity e = 0;
    int place = -1;
    while (read > 0 && (read = nodegraph_read_line(file, &line, &capacity)) > 0) {
        char* rest = strchr(line, ' ');
        if (!rest) {
            continue;
        }
        *rest++ = 0;
        if (!strcmp(line, "entity")) {
            place = nodegraph_read_index(rest);
            e = place >= 0 && (size_t) place < list->size ? list->data[place] : 0;
            continue;
        }
        if (!e) {
            continue;
        }
        if (!strcmp(line, "parent")) {
            const int p = nodegraph_read_index(rest);
            if (p >= 0 && p < place) {
                zox_set_parent_non_fragment(world, e, list->data[p]);
            } else {
                read = -1;
            }
        } else if (!strcmp(line, "name")) {
            set_ZoxName(world, e, rest);
        } else if (!strcmp(line, "is")) {
            const entity prefab = nodegraph_prefab_find(world, rest);
            if (prefab) {
                ecs_add_pair(world, e, EcsIsA, prefab);
            }
        } else if (!strcmp(line, "add")) {
            const entity id = ecs_lookup(world, rest);
            if (id && !nodegraph_transient_id(id)) {
                ecs_add_id(world, e, id);
            }
        } else if (!strcmp(line, "link")) {
            char* target = strrchr(rest, ' ');
            if (target) {
                *target++ = 0;
                const entity relation = ecs_lookup(world, rest);
                const int t = nodegraph_read_index(target);
                if (t < 0 || (size_t) t >= list->size) {
                    read = -1;
                } else if (relation && !nodegraph_transient_id(relation)) {
                    ecs_add_pair(world, e, relation, list->data[t]);
                }
            }
        } else if (!strcmp(line, "set")) {
            char* value = strchr(rest, ' ');
            if (!value) {
                continue;
            }
            *value++ = 0;
            const entity id = !strcmp(rest, "editor.NodegraphPlace") ? zox_id(NodegraphPlace) : ecs_lookup(world, rest);
            const ecs_type_info_t* info = id ? ecs_get_type_info(world, id) : NULL;
            if (!info || !info->size || !nodegraph_plain_data(info) ||
                nodegraph_transient_id(id)) {
                continue;
            }
            byte* data = calloc(1, info->size);
            byte decoded = data && strlen(value) == (size_t) info->size * 2;
            for (int b = 0; decoded && b < info->size; b++) {
                unsigned int v;
                decoded = isxdigit((unsigned char) value[b * 2]) && isxdigit((unsigned char) value[b * 2 + 1]) &&
                    sscanf(value + b * 2, "%2x", &v) == 1;
                if (decoded) {
                    data[b] = (byte) v;
                }
            }
            if (decoded) {
                zox_set_id_bytes(e, id, info->size, data);
            } else {
                read = -1;
            }
            free(data);
        }
    }
    free(line);
    fclose(file);
    const entity graph = read >= 0 && list->size ? list->data[0] : 0;
    if (!graph) {
        for (size_t i = list->size; i-- > 0;) {
            zox_delete_safe(list->data[i]);
        }
        zox_loge("[load_nodegraph] invalid graph [%s]", path);
    } else if (parent) {
        zox_set_parent_non_fragment(world, graph, parent);
    }
    dispose_entity_array_d(list);
    return graph;
}
