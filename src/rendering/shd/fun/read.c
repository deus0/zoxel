static char* zox_read_shader_file(const char *filepath) {
    FILE *file = fopen(filepath, "rb");
    if (!file) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);
    char *buffer = malloc(size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }
    size_t read_bytes = fread(buffer, 1, size, file);
    if (read_bytes != (size_t) size) {
        free(buffer);
        fclose(file);
        return NULL;
    }
    buffer[size] = '\0'; // null terminate exactly here
    fclose(file);
    return buffer;
}

// a shader's source, an #include "file" line (from its folder) replaced by that file: a variant of a shader with its own
//  defines (xr/eye_pass.frag: render_texture_rgb.frag reading both eyes' layers)
char* zox_read_shader(const char *filepath) {
    char* source = zox_read_shader_file(filepath);
    char* include = source ? strstr(source, "#include \"") : NULL;
    if (!include) {
        return source;
    }
    char* name = include + 10;
    char* name_end = strchr(name, '"');
    if (!name_end) {
        return source;
    }
    const char* slash = strrchr(filepath, char_slash);
    const int folder = slash ? (int) (slash - filepath + 1) : 0;
    char path[512];
    snprintf(path, sizeof(path), "%.*s%.*s", folder, filepath, (int) (name_end - name), name);
    char* included = zox_read_shader(path);
    if (!included) {
        zox_loge("[shader] [%s] can't include [%s]", filepath, path);
        return source;
    }
    const size_t before = include - source;
    char* output = malloc(before + strlen(included) + strlen(name_end + 1) + 1);
    memcpy(output, source, before);
    strcpy(output + before, included);
    strcat(output, name_end + 1);
    free(included);
    free(source);
    return output;
}
