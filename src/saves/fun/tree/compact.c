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

// Compact an unloaded journal under exclusive ownership. The temporary tree lives
// in ECS during replay and is destroyed before returning.
byte save_tree_compact(ecs* world, const char* path) {
    if (!path || !*path || !zox_world_writable(world)) return 0;
    FILE* source = save_journal_open_managed(path, 0);
    if (!source) return 0;
    long committed;
    const entity root = save_tree_read_prefix(world, source, &committed);
    if (!root) {
        fclose(source);
        return 0;
    }

    // The loaded values already reflect the committed LOD history. Include them all.
    zox_setv(root, SaveLod, UINT8_MAX);
    const size_t name_size = strlen(path) + sizeof(".compact.") + 20;
    char* temporary = malloc(name_size);
    byte done = 0;
    if (temporary) {
        snprintf(temporary, name_size, "%s.compact.%llu", path, (unsigned long long) zox_span_now());
        FILE* dest = fopen(temporary, "wbx");
        if (dest) {
            const byte written = save_tree_write(world, root, dest) && save_tree_sync(dest);
            const byte closed = fclose(dest) == 0;
            done = written && closed && save_tree_replace_file(temporary, path);
            if (!done) remove(temporary);
        }
        free(temporary);
    }
    zox_delete(root);
    fclose(source);
    return done;
}
