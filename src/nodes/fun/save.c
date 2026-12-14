// Saving a graph: a text file of the graph and everything under it (its nodes, their pins and the shapes they own,
//  its variables), so any module's nodes save with no code of their own
//  - each entity: its prefab (is, its name without the id its spawn appended), parent (by its place in the file), name, tags (add), plain data components (set,
//    their bytes in hex: any component with no hooks, so every node's data) and links to the others (link, by place)
//  - not saved: links out of the graph (a wfc node's source model), components with hooks (arrays, logged), its stack, its flecs
//    names (a loaded one gets new ones); bytes as this machine lays them out
#define nodegraph_save_max 1024

static int nodegraph_save_gather(ecs* world, entity e, entity* list, int count) {
    if (count >= nodegraph_save_max || zox_has(e, NodeSnapshot)) {
        return count;
    }
    list[count++] = e;
    entity children[256];
    const uint n = zox_get_children(world, e, children, 256);
    for (uint i = 0; i < n; i++) {
        count = nodegraph_save_gather(world, children[i], list, count);
    }
    return count;
}

// a prefab's name without the entity id its spawn appended (prefab_node_model_3157: prefab_node_model), the same in
//  every build and run
static void nodegraph_prefab_stem(const char* name, char* stem, int size) {
    snprintf(stem, size, "%s", name);
    char* end = strrchr(stem, '_');
    if (end && end[1] && strspn(end + 1, "0123456789") == strlen(end + 1)) {
        *end = 0;
    }
}

// the prefab named stem (as saved), its id whatever this run gave it
static entity nodegraph_prefab_find(ecs* world, const char* stem) {
    ecs_iter_t it = ecs_each_id(world, EcsPrefab);
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            char found[128];
            const char* name = ecs_get_name(world, it.entities[i]);
            nodegraph_prefab_stem(name ? name : "", found, sizeof(found));
            if (!strcmp(found, stem)) {
                const entity prefab = it.entities[i];
                ecs_iter_fini(&it);
                return prefab;
            }
        }
    }
    return 0;
}

static int nodegraph_save_place(const entity* list, int count, entity e) {
    for (int i = 0; i < count; i++) {
        if (list[i] == e) {
            return i;
        }
    }
    return -1;
}

// the relationships that don't fragment (links: NodeLink, VariableLink..): not in an entity's type, asked for each
static int nodegraph_save_links(ecs* world, entity* links, int max) {
    int count = 0;
    ecs_iter_t it = ecs_each_id(world, EcsDontFragment);
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count && count < max; i++) {
            links[count++] = it.entities[i];
        }
    }
    return count;
}

// writes graph to path, 1 if it did
byte save_nodegraph(ecs* world, entity graph, const char* path) {
    FILE* file = fopen(path, "w");
    if (!file) {
        zox_loge("[save_nodegraph] can't write [%s]", path);
        return 0;
    }
    static entity list[nodegraph_save_max];
    const int count = nodegraph_save_gather(world, graph, list, 0);
    entity links[512];
    const int links_count = nodegraph_save_links(world, links, 512);
    for (int i = 0; i < count; i++) {
        const entity e = list[i];
        fprintf(file, "entity %i\n", i);
        const int parent = i ? nodegraph_save_place(list, count, zox_get_parent(world, e)) : -1;
        if (parent >= 0) {
            fprintf(file, "parent %i\n", parent);
        }
        if (zox_has(e, ZoxName)) {
            fprintf(file, "name %s\n", zox_get(e, ZoxName)->value);
        }
        // its own ids, then what it inherits (its prefab's: a prefab's name has a spawn number, another session's
        //  lookup can miss it, so a loaded one's whole without it)
        ecs_id_t ids[256];
        int ids_count = 0;
        for (entity from = e, depth = 0; from && depth < 4; from = ecs_get_target(world, from, EcsIsA, 0), depth++) {
            const ecs_type_t* type = ecs_get_type(world, from);
            for (int j = 0; type && j < type->count && ids_count < 256; j++) {
                const ecs_id_t id = type->array[j];
                byte seen = (from != e && (ecs_id_is_pair(id) || id == EcsPrefab));
                for (int k = 0; k < ids_count && !seen; k++) {
                    seen = ids[k] == id;
                }
                if (!seen) {
                    ids[ids_count++] = id;
                }
            }
        }
        for (int j = 0; j < ids_count; j++) {
            const ecs_id_t id = ids[j];
            if (ecs_id_is_pair(id)) {
                if (ECS_PAIR_FIRST(id) == EcsIsA) {
                    char stem[128];
                    const char* prefab = ecs_get_name(world, ecs_pair_second(world, id));
                    nodegraph_prefab_stem(prefab ? prefab : "", stem, sizeof(stem));
                    fprintf(file, "is %s\n", stem);
                }
                continue;   // ChildOf (its parent), names
            }
            // its stack a cache of its nodes (fun/stack.c), compiled again as it runs
            if (id == zox_id(ZoxName) || id == ecs_id(EcsParent) || id == EcsPrefab || id == zox_id(GraphStack)) {
                continue;
            }
            char* name = ecs_get_path(world, id);
            const ecs_type_info_t* info = ecs_get_type_info(world, id);
            if (!info || !info->size) {
                fprintf(file, "add %s\n", name);
            } else if (!info->hooks.ctor && !info->hooks.copy && !info->hooks.dtor) {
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
        for (int l = 0; l < links_count; l++) {
            for (int k = 0; ; k++) {
                const entity target = ecs_get_target(world, e, links[l], k);
                const int place = target ? nodegraph_save_place(list, count, target) : -1;
                if (!target) {
                    break;
                }
                if (place >= 0) {
                    char* name = ecs_get_path(world, links[l]);
                    fprintf(file, "link %s %i\n", name, place);
                    ecs_os_free(name);
                }
            }
        }
    }
    fclose(file);
    return 1;
}

// reads a graph saved by save_nodegraph under parent, 0 if it couldn't
entity load_nodegraph(ecs* world, entity parent, const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        zox_loge("[load_nodegraph] can't read [%s]", path);
        return 0;
    }
    static entity list[nodegraph_save_max];
    int count = 0;
    char line[1024];
    // its entities first: links reach forward
    while (fgets(line, sizeof(line), file) && count < nodegraph_save_max) {
        if (!strncmp(line, "entity ", 7)) {
            list[count++] = zox_new();
        }
    }
    rewind(file);
    entity e = 0;
    int place = -1;
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = 0;
        char* rest = strchr(line, ' ');
        if (!rest) {
            continue;
        }
        *rest++ = 0;
        if (!strcmp(line, "entity")) {
            place = atoi(rest);
            e = place >= 0 && place < count ? list[place] : 0;
            continue;
        }
        if (!e) {
            continue;
        }
        if (!strcmp(line, "parent")) {
            const int p = atoi(rest);
            if (p >= 0 && p < count) {
                zox_set_parent_non_fragment(world, e, list[p]);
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
            if (id) {
                ecs_add_id(world, e, id);
            }
        } else if (!strcmp(line, "link")) {
            char* target = strrchr(rest, ' ');
            if (target) {
                *target++ = 0;
                const entity relation = ecs_lookup(world, rest);
                const int t = atoi(target);
                if (relation && t >= 0 && t < count) {
                    ecs_add_pair(world, e, relation, list[t]);
                }
            }
        } else if (!strcmp(line, "set")) {
            char* value = strchr(rest, ' ');
            if (!value) {
                continue;
            }
            *value++ = 0;
            const entity id = ecs_lookup(world, rest);
            const ecs_type_info_t* info = id ? ecs_get_type_info(world, id) : NULL;
            if (!info || !info->size || info->hooks.ctor || info->hooks.copy || info->hooks.dtor) {
                continue;
            }
            byte* data = calloc(1, info->size);
            byte read = strlen(value) == (size_t) info->size * 2;
            for (int b = 0; read && b < info->size; b++) {
                unsigned int v;
                read = sscanf(value + b * 2, "%2x", &v) == 1;
                data[b] = (byte) v;
            }
            if (read) {
                ecs_set_id(world, e, id, info->size, data);
            } else {
                zox_logw("[load_nodegraph] couldn't read [%s] [%s]", rest, value);
            }
            free(data);
        }
    }
    fclose(file);
    if (count && parent) {
        zox_set_parent_non_fragment(world, list[0], parent);
    }
    return count ? list[0] : 0;
}
