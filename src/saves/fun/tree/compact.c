static byte save_tree_sync(FILE* file) {
#ifdef zox_windows
    return _commit(_fileno(file)) == 0;
#else
    return fsync(fileno(file)) == 0;
#endif
}

static byte save_tree_replace_file(const char* temporary, const char* path) {
#ifdef zox_windows
    return MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporary, path) == 0;
#endif
}

// Keep both locks through replacement, then retain the replacement stream for appending.
static byte save_tree_rewrite_journal(
    ecs* world, entity root, const char* path, FILE** source, long* committed, byte force)
{
    save_tree_buffer buffer = { 0 };
    const byte encoded = save_tree_encode(world, &buffer, root, root, 0, 0, 1);
    const size_t size = buffer.length + save_frame_header_size;
    if (!encoded || !buffer.length || (!force && size > (size_t) *committed / 2)) {
        free(buffer.data);
        return 0;
    }
    const size_t name_size = strlen(path) + sizeof(".compact.") + 20;
    char* temporary = malloc(name_size);
    byte done = 0;
    if (temporary) {
        snprintf(temporary, name_size, "%s.compact.%llu", path, (unsigned long long) zox_span_now());
        FILE* dest = save_journal_open_managed(temporary, 1);
        if (dest) {
            done = setvbuf(dest, NULL, _IONBF, 0) == 0 &&
                save_frame_write(dest, buffer.data, buffer.length) && save_tree_sync(dest) &&
                save_tree_replace_file(temporary, path);
            if (done) {
                fclose(*source);
                *source = dest;
                *committed = (long) size;
            } else {
                fclose(dest);
                remove(temporary);
            }
        }
        free(temporary);
    }
    free(buffer.data);
    return done;
}

// Compact an unloaded journal under exclusive ownership.
byte save_tree_compact(ecs* world, const char* path) {
    if (!path || !*path || !zox_world_writable(world)) return 0;
    FILE* source = save_journal_open_managed(path, 0);
    if (!source) return 0;
    long committed;
    save_replay_links links = { 0 };
    const entity root = save_tree_read_prefix(world, source, &committed, NULL, &links);
    const byte done = root && save_replay_links_resolve(world, &links) &&
        save_tree_rewrite_journal(world, root, path, &source, &committed, 1);
    free(links.records);
    if (root) zox_delete(root);
    fclose(source);
    return done;
}
