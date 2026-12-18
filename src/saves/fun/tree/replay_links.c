typedef struct {
    entity member;
    entity definition;
    ulong target;
    size_t sequence;
} save_replay_link;

typedef struct {
    save_replay_link* records;
    size_t count;
    size_t capacity;
} save_replay_links;

static byte save_replay_link_add(save_replay_links* links, entity member, entity definition, ulong target) {
    if (links->count == links->capacity) {
        const size_t next = links->capacity ? links->capacity * 2 : 32;
        if (next <= links->capacity || next > SIZE_MAX / sizeof(*links->records)) return 0;
        save_replay_link* records = realloc(links->records, next * sizeof(*records));
        if (!records) return 0;
        links->records = records;
        links->capacity = next;
    }
    const size_t sequence = links->count;
    links->records[links->count++] = (save_replay_link) { member, definition, target, sequence };
    return 1;
}

static byte save_replay_link_remove_branch(ecs* world, save_replay_links* links, entity member, uint depth) {
    if (depth >= 256) return 0;
    const ID* id = zox_get(member, ID);
    if (id && id->value && !save_replay_link_add(links, 0, 0, id->value)) return 0;
    iter children = zox_children(world, member);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (!save_replay_link_remove_branch(world, links, children.entities[i], depth + 1)) {
                zox_children_end(children);
                return 0;
            }
        }
    }
    return 1;
}

static int save_replay_link_order(const void* left, const void* right) {
    const save_replay_link* a = left;
    const save_replay_link* b = right;
    if (a->member != b->member) return a->member < b->member ? -1 : 1;
    if (a->definition != b->definition) return a->definition < b->definition ? -1 : 1;
    if (!a->member) return (a->target > b->target) - (a->target < b->target);
    return (a->sequence > b->sequence) - (a->sequence < b->sequence);
}

static byte save_replay_link_target_removed(const save_replay_links* links, size_t removed, ulong target) {
    const save_replay_link key = { .target = target };
    return removed && bsearch(&key, links->records, removed, sizeof(*links->records), save_replay_link_order);
}

// Apply the final link operations for each surviving source. A clear supersedes
// earlier targets, and a removed target no longer participates in replay.
static byte save_replay_links_resolve(ecs* world, save_replay_links* links) {
    if (!links->count) return 1;
    qsort(links->records, links->count, sizeof(*links->records), save_replay_link_order);
    size_t removed = 0;
    while (removed < links->count && !links->records[removed].member) removed++;
    for (size_t i = removed; i < links->count;) {
        const entity member = links->records[i].member;
        const entity definition = links->records[i].definition;
        size_t begin = i;
        byte cleared = 0;
        do {
            if (!links->records[i].target) {
                begin = i + 1;
                cleared = 1;
            }
            i++;
        } while (i < links->count && links->records[i].member == member &&
            links->records[i].definition == definition);
        if (!zox_alive(member)) continue;
        if (cleared) zox_unlink_all_internal(world, member, definition);
        for (size_t j = begin; j < i; j++) {
            const ulong id = links->records[j].target;
            const entity target = resolve_entity_id(world, id);
            if (target) zox_link_internal(world, member, definition, target);
            else if (!save_replay_link_target_removed(links, removed, id)) {
                zox_logw("saves, [%s]'s [%s] links to [%lu], missing", zox_get_name(member), zox_get_name(definition), id);
                return 0;
            }
        }
    }
    return 1;
}
