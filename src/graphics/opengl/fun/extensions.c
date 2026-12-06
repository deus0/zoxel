static inline byte zox_gpu_extension_supported(const char* name) {
#ifdef zox_gles2
    const char* extensions = (const char*) glGetString(GL_EXTENSIONS);
    if (!extensions || !name) {
        return 0;
    }
    const size_t length = strlen(name);
    while (*extensions) {
        while (*extensions == ' ') {
            extensions++;
        }
        if (!strncmp(extensions, name, length) && (extensions[length] == ' ' || !extensions[length])) {
            return 1;
        }
        extensions = strchr(extensions, ' ');
        if (!extensions) {
            break;
        }
    }
    return 0;
#else
    int count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (int i = 0; i < count; i++) {
        const char* extension = (const char*) glGetStringi(GL_EXTENSIONS, i);
        if (extension && !strcmp(extension, name)) {
            return 1;
        }
    }
    return 0;
#endif
}
