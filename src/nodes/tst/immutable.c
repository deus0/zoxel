// graphs are never written by their runs (shared by every process): a test saves a graph's text (save_nodegraph)
//  before its runs and after, the two the same (tst texture_graph_fill); not seen: links out of the graph
char* zox_tst_graph_text(ecs* world, entity graph, const char* name) {
    const char* path = zox_tst_path(name);
    if (!save_nodegraph(world, graph, path)) {
        return NULL;
    }
    FILE* file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    rewind(file);
    char* text = calloc(size + 1, 1);
    if (size > 0 && fread(text, (size_t) size, 1, file) != 1) {
        free(text);
        text = NULL;
    }
    fclose(file);
    return text;
}

// checks graph's text is before's (zox_tst_graph_text), frees before
void zox_tst_graph_unchanged(ecs* world, entity graph, char* before) {
    char* after = zox_tst_graph_text(world, graph, "graph_after.txt");
    zox_tst_check(before && after && !strcmp(before, after), "graph [%s] was written by its runs (see %s)",
        zox_getn(graph), zox_tst_path("graph_after.txt"));
    free(before);
    free(after);
}
