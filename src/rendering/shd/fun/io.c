char* load_file_shader_source(const char* path, const int ubo_size) {
    char* read = zox_read_shader(path);
    if (!read) {
        return 0;
    }
    const size_t path_length = strlen(path);
    const byte fragment = path_length > 5 && strcmp(path + path_length - 5, ".frag") == 0;
    char* source = shader_add_view(read, fragment);
    free(read);
    if (!source) {
        return 0;
    }
    // zox_log("+ shader processing with ver [%i] es [%s] ubo_size [%i]", shader_opengl_version, (shader_include_es ? "es" : ""), ubo_size);
    // zox_log(" - source [%s]\n%s", path, source)
    // zox_log("-------------------------------")
    char* source_precision = append_shader_precision(source, shader_precision);
    free(source);
    if (!source_precision) {
        zox_loge("[sourcep] is invalid");
        return 0;
    }
    // glsl 300 and up (not gles2): outlines' mask output (a second colour output, doc/features/outlines.md), bloom's
    //  textureLod (doc/plans/hdr.md)
    //  and multiview's header (doc/plans/multiview.md), before the precision line
    if (shader_opengl_version >= 300) {
        const char* define = "#define zox_glsl300\n#define zox_outlines\n";
        const char* multiview = zox_gpu_multiview_header();
        char* defined = malloc(strlen(multiview) + strlen(define) + strlen(source_precision) + 1);
        strcpy(defined, multiview);
        strcat(defined, define);
        strcat(defined, source_precision);
        free(source_precision);
        source_precision = defined;
    }
    // Example: #version 320 es
    char* source2 = append_shader_version(source_precision, shader_opengl_version, is_shaders_es);
    free(source_precision);
    if (!source2) {
        zox_loge("[source2] is invalid");
        return 0;
    }
    char* source3 = source2;
    if (shader_opengl_version == 100) {
        source3 = convert_to_gles2_shader(source2);
        free(source2);
        if (!source3) {
            zox_loge("[source3] is invalid");
            return 0;
        }
    }
    char* source4 = process_ubo_max_define(source3, ubo_size);
    free(source3);
    if (!source4) {
        zox_loge("[source4] is invalid");
        return 0;
    }
    if (is_log_shaders) {
        zox_log("final source [%s]\n%s", path, source4);
        zox_log("-------------------------------");
    }
    return source4;
}

void dispose_files_shaders() {
    zox_logv(" > disposing [%i] [shaders]", files_hashmap_shaders->size);
    string_hashmap_dispose(files_hashmap_shaders);
    dispose_shader_view();
    files_hashmap_shaders = NULL;
    free(files_shaders);
    files_shaders = NULL;
}
