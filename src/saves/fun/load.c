static byte load_file_struct_range(const char *game_path, const char *filename, void *data, size_t size, size_t minimum) {
    char *path = join_path(game_path, filename);
    if (!path) {
        zox_loge("[load_file_struct] failed to build path");
        return 0;
    }
    FILE *file = fopen(path, "rb");
    if (!file) {
        zox_loge("[load_file_struct] failed opening [%s]", path);
        free(path);
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        free(path);
        return 0;
    }
    long file_size = ftell(file);
    if (file_size < 0) {
        fclose(file);
        free(path);
        return 0;
    }
    rewind(file);
    if ((size_t) file_size < minimum || (size_t) file_size > size) {
        zox_loge("[load_file_struct] invalid file size (%ld outside [%zu, %zu]): %s",
            file_size, minimum, size, path);
        fclose(file);
        free(path);
        return 0;
    }
    memset(data, 0, size);
    if (file_size > 0 && fread(data, (size_t) file_size, 1, file) != 1) {
        zox_loge("[load_file_struct] failed reading [%s]", path);
        fclose(file);
        free(path);
        return 0;
    }
    fclose(file);
    free(path);
    return 1;
}

byte load_file_struct(const char *game_path, const char *filename, void *data, size_t size) {
    return load_file_struct_range(game_path, filename, data, size, size);
}

byte load_file_struct_prefix(const char *game_path, const char *filename, void *data, size_t size, size_t minimum) {
    return load_file_struct_range(game_path, filename, data, size, minimum);
}
