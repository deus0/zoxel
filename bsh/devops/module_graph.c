#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    char **items;
    size_t count;
    size_t capacity;
} StringList;

typedef struct HashEntry {
    char *key;
    void *value;
    struct HashEntry *next;
} HashEntry;

typedef struct {
    HashEntry **buckets;
    size_t size;
} Hash;

typedef struct {
    char *module;
    char *path;
    char *raw;
    char *clean;
} SourceFile;

typedef struct {
    char *name;
    char *path;
    int line;
} Evidence;

typedef struct {
    char *consumer;
    char *provider;
    char *kind;
    Evidence *items;
    size_t count;
    size_t capacity;
} Edge;

static Hash owners;
static Hash namespaces;
static Hash data_owners;
static Hash module_names;
static Hash edge_map;
static Hash manual_error_map;
static SourceFile *files;
static size_t file_count;
static size_t file_capacity;
static Edge **edges;
static size_t edge_count;
static size_t edge_capacity;
static StringList manual_errors;
static StringList manual_error_consumers;

static void *xmalloc(size_t size) {
    void *result = malloc(size ? size : 1);
    if (!result) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    return result;
}

static void *xrealloc(void *memory, size_t size) {
    void *result = realloc(memory, size ? size : 1);
    if (!result) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    return result;
}

static char *xstrdup(const char *text) {
    char *result = strdup(text);
    if (!result) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    return result;
}

static char *xstrndup(const char *text, size_t length) {
    char *result = xmalloc(length + 1);
    memcpy(result, text, length);
    result[length] = 0;
    return result;
}

static unsigned long long hash_text(const char *text) {
    unsigned long long hash = 1469598103934665603ULL;
    while (*text) {
        hash ^= (unsigned char) *text++;
        hash *= 1099511628211ULL;
    }
    return hash;
}

static void hash_init(Hash *hash) {
    hash->size = 16384;
    hash->buckets = calloc(hash->size, sizeof(HashEntry *));
    if (!hash->buckets) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
}

static void *hash_get(const Hash *hash, const char *key) {
    HashEntry *entry = hash->buckets[hash_text(key) % hash->size];
    while (entry) {
        if (!strcmp(entry->key, key)) return entry->value;
        entry = entry->next;
    }
    return NULL;
}

static void hash_set(Hash *hash, const char *key, void *value) {
    size_t index = hash_text(key) % hash->size;
    HashEntry *entry = hash->buckets[index];
    while (entry) {
        if (!strcmp(entry->key, key)) {
            entry->value = value;
            return;
        }
        entry = entry->next;
    }
    entry = xmalloc(sizeof(HashEntry));
    entry->key = xstrdup(key);
    entry->value = value;
    entry->next = hash->buckets[index];
    hash->buckets[index] = entry;
}

static void list_add(StringList *list, const char *text) {
    if (list->count == list->capacity) {
        list->capacity = list->capacity ? list->capacity * 2 : 8;
        list->items = xrealloc(list->items, list->capacity * sizeof(char *));
    }
    list->items[list->count++] = xstrdup(text);
}

static int list_contains(const StringList *list, const char *text) {
    for (size_t i = 0; i < list->count; i++) if (!strcmp(list->items[i], text)) return 1;
    return 0;
}

static void list_add_unique(StringList *list, const char *text) {
    if (!list_contains(list, text)) list_add(list, text);
}

static void add_named(Hash *hash, const char *name, const char *module) {
    StringList *list = hash_get(hash, name);
    if (!list) {
        list = calloc(1, sizeof(StringList));
        if (!list) exit(1);
        hash_set(hash, name, list);
    }
    list_add_unique(list, module);
}

static const char *sole_provider(const char *name) {
    StringList *list = hash_get(&owners, name);
    return list && list->count == 1 ? list->items[0] : NULL;
}

static const char *sole_data_provider(const char *name) {
    StringList *functions = hash_get(&owners, name);
    StringList *data = hash_get(&data_owners, name);
    const char *provider = NULL;
    size_t count = 0;
    if (functions) {
        for (size_t i = 0; i < functions->count; i++) {
            provider = functions->items[i];
            count++;
        }
    }
    if (data) {
        for (size_t i = 0; i < data->count; i++) {
            if (!functions || !list_contains(functions, data->items[i])) {
                provider = data->items[i];
                count++;
            }
        }
    }
    return count == 1 ? provider : NULL;
}

static char *read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        exit(1);
    }
    if (fseek(file, 0, SEEK_END)) exit(1);
    long length = ftell(file);
    if (length < 0) exit(1);
    rewind(file);
    char *source = xmalloc((size_t) length + 1);
    if (fread(source, 1, (size_t) length, file) != (size_t) length) exit(1);
    fclose(file);
    source[length] = 0;
    return source;
}

static char *clean_source(const char *source) {
    size_t length = strlen(source);
    char *result = xstrdup(source);
    enum { code, line_comment, block_comment, string, character } state = code;
    for (size_t i = 0; i < length; i++) {
        char current = source[i];
        char following = i + 1 < length ? source[i + 1] : 0;
        if (state == code) {
            if (current == '/' && following == '/') {
                result[i] = result[i + 1] = ' ';
                i++;
                state = line_comment;
            } else if (current == '/' && following == '*') {
                result[i] = result[i + 1] = ' ';
                i++;
                state = block_comment;
            } else if (current == '"') {
                result[i] = ' ';
                state = string;
            } else if (current == '\'') {
                result[i] = ' ';
                state = character;
            }
        } else if (state == line_comment) {
            if (current == '\n') state = code;
            else result[i] = ' ';
        } else if (state == block_comment) {
            if (current == '*' && following == '/') {
                result[i] = result[i + 1] = ' ';
                i++;
                state = code;
            } else if (current != '\n') result[i] = ' ';
        } else {
            if (current == '\\' && following) {
                result[i] = result[i + 1] = ' ';
                i++;
            } else {
                if (current != '\n') result[i] = ' ';
                if ((state == string && current == '"') || (state == character && current == '\'')) state = code;
            }
        }
    }
    return result;
}

static int directive_kind(const char *line, char **kind, const char **expression) {
    static const regex_t *unused;
    (void) unused;
    const char *cursor = line;
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    if (*cursor++ != '#') return 0;
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    const char *start = cursor;
    while (isalpha((unsigned char) *cursor)) cursor++;
    if (start == cursor) return 0;
    *kind = xstrndup(start, (size_t) (cursor - start));
    *expression = cursor;
    return !strcmp(*kind, "if") || !strcmp(*kind, "ifdef") || !strcmp(*kind, "ifndef") ||
           !strcmp(*kind, "elif") || !strcmp(*kind, "else") || !strcmp(*kind, "endif");
}

static int excluded_universe_branch(const char *kind, const char *expression) {
    if (!strcmp(kind, "ifndef")) {
        while (*expression == ' ' || *expression == '\t') expression++;
        if (!strncmp(expression, "zox_module_universe", 19)) {
            expression += 19;
            while (*expression == ' ' || *expression == '\t') expression++;
            if (!*expression) return 1;
        }
    }
    if (!strstr(expression, "zox_module_universe")) return 0;
    const char *match = strstr(expression, "!");
    const char *defined = strstr(expression, "defined");
    return match && defined && match < defined;
}

static char *isolate_source(const char *source) {
    char *result = xstrdup(source);
    size_t offset = 0;
    int depth = 0;
    int excluded = 0;
    while (source[offset]) {
        size_t start = offset;
        while (source[offset] && source[offset] != '\n') offset++;
        size_t length = offset - start;
        char *line = xstrndup(source + start, length);
        char *kind = NULL;
        const char *expression = NULL;
        int directive = directive_kind(line, &kind, &expression);
        if (directive && (!strcmp(kind, "if") || !strcmp(kind, "ifdef") || !strcmp(kind, "ifndef"))) {
            depth++;
            if (!excluded && excluded_universe_branch(kind, expression)) excluded = depth;
        }
        if (excluded) memset(result + start, ' ', length);
        if (directive && !strcmp(kind, "endif")) {
            if (excluded == depth) excluded = 0;
            depth--;
        }
        free(kind);
        free(line);
        if (source[offset] == '\n') offset++;
    }
    return result;
}

static regex_t re_define;
static regex_t re_macro;
static regex_t re_typedef;
static regex_t re_function;
static regex_t re_data;
static regex_t re_local;
static regex_t re_namespace;
static regex_t re_add_module;
static regex_t re_include;
static regex_t re_pointer;
static regex_t re_array;
static regex_t re_parentheses;

static void compile_regex(regex_t *regex, const char *pattern) {
    int error = regcomp(regex, pattern, REG_EXTENDED);
    if (error) {
        char message[256];
        regerror(error, regex, message, sizeof(message));
        fprintf(stderr, "regex: %s\n", message);
        exit(1);
    }
}

static void regexes_initialize(void) {
    compile_regex(&re_define, "^[ \t]*#[ \t]*define[ \t]+([a-zA-Z_][a-zA-Z_0-9]*)");
    compile_regex(&re_macro, "^[ \t]*(zoxc|zox_tag)[a-zA-Z_0-9]*\\([ \t]*([a-zA-Z_][a-zA-Z_0-9]*)");
    compile_regex(&re_typedef, "^[ \t]*\\}[ \t]*([a-zA-Z_][a-zA-Z_0-9]*)[ \t]*;");
    compile_regex(&re_function, "^[ \t]*(static[ \t]+|inline[ \t]+)*[a-zA-Z_][a-zA-Z_0-9]*[a-zA-Z_0-9 \t*]*[ \t*]+([a-zA-Z_][a-zA-Z_0-9]*)[ \t]*\\(");
    compile_regex(&re_data, "^([a-zA-Z_][a-zA-Z_0-9]*[ \t]+)*[a-zA-Z_][a-zA-Z_0-9]*([ \t]+|[ \t]*\\*+[ \t]*)([a-zA-Z_][a-zA-Z_0-9]*)[ \t]*(\\[[^;\n]*\\][ \t]*)*[=;]");
    compile_regex(&re_local, "^[ \t]+(const[ \t]+)?[a-zA-Z_][a-zA-Z_0-9]*([ \t]+|[ \t]*\\*+[ \t]*)([a-zA-Z_][a-zA-Z_0-9]*)[ \t]*(\\[[^]]*\\])?[ \t]*(=[^;]*)?;");
    compile_regex(&re_namespace, "zox_module[ \t\r\n]*\\([ \t\r\n]*([a-zA-Z_][a-zA-Z_0-9]*)");
    compile_regex(&re_add_module, "zox_add_module[ \t]*\\([ \t]*([a-zA-Z_][a-zA-Z_0-9]*)");
    compile_regex(&re_include, "#[ \t]*include[ \t]*\"([^\"]+)\"");
    compile_regex(&re_pointer, "\\([ \t\r\n]*\\*[ \t\r\n]*([a-zA-Z_][a-zA-Z_0-9]*)[ \t\r\n]*\\)");
    compile_regex(&re_array, "\\[[^]]*\\]");
    compile_regex(&re_parentheses, "\\([^()]*\\)");
}

static char *match_text(const char *source, regmatch_t match) {
    return xstrndup(source + match.rm_so, (size_t) (match.rm_eo - match.rm_so));
}

static char *next_line(const char *source, size_t *offset) {
    size_t start = *offset;
    while (source[*offset] && source[*offset] != '\n') (*offset)++;
    char *line = xstrndup(source + start, *offset - start);
    if (source[*offset] == '\n') (*offset)++;
    return line;
}

static void extract_declarations(SourceFile *file) {
    size_t offset = 0;
    while (file->clean[offset]) {
        size_t line_start = offset;
        char *line = next_line(file->clean, &offset);
        regmatch_t matches[5];
        if (!regexec(&re_define, line, 2, matches, 0)) {
            char *name = match_text(line, matches[1]);
            add_named(&owners, name, file->module);
            free(name);
        }
        if (!regexec(&re_macro, line, 3, matches, 0)) {
            char *name = match_text(line, matches[2]);
            add_named(&owners, name, file->module);
            free(name);
        }
        if (!regexec(&re_typedef, line, 2, matches, 0)) {
            char *name = match_text(line, matches[1]);
            add_named(&owners, name, file->module);
            free(name);
        }
        const char *statement = line;
        while (*statement == ' ' || *statement == '\t') statement++;
        if (!regexec(&re_function, line, 5, matches, 0) &&
            strncmp(statement, "return", 6) && strncmp(statement, "if", 2) && strncmp(statement, "while", 5) &&
            strncmp(statement, "for", 3) && strncmp(statement, "switch", 6)) {
            const char *signature = file->clean + line_start;
            const char *end = strpbrk(signature, ";{}");
            if (end && *end == '{') {
                const char *open = strchr(signature, '(');
                const char *close = strstr(open ? open : "", ")");
                if (open && close && close < end) {
                    char *name = match_text(line, matches[2]);
                    add_named(&owners, name, file->module);
                    free(name);
                }
            }
        }
        free(line);
    }
}

static void extract_data(SourceFile *file) {
    size_t offset = 0;
    while (file->clean[offset]) {
        char *line = next_line(file->clean, &offset);
        regmatch_t matches[6];
        if (isalpha((unsigned char) line[0]) || line[0] == '_') {
            if (strncmp(line, "extern", 6) && strncmp(line, "typedef", 7) && strncmp(line, "return", 6) &&
                strncmp(line, "static", 6) &&   // private to its module
                !regexec(&re_data, line, 6, matches, 0)) {
                char *name = match_text(line, matches[3]);
                add_named(&data_owners, name, file->module);
                free(name);
            }
        }
        free(line);
    }
}

static void extract_namespaces(SourceFile *file) {
    size_t offset = 0;
    size_t length = strlen(file->clean);
    while (offset < length) {
        regmatch_t matches[2];
        if (regexec(&re_namespace, file->clean + offset, 2, matches, 0)) break;
        char *name = match_text(file->clean + offset, matches[1]);
        add_named(&namespaces, name, file->module);
        free(name);
        offset += (size_t) matches[0].rm_eo;
    }
}

static void add_file(const char *module, const char *path, int isolated, int data_mode) {
    char *raw = read_file(path);
    if (data_mode && !strncmp(raw, "// Generated by bsh/devops/header.c", 35)) {
        free(raw);
        return;
    }
    if (file_count == file_capacity) {
        file_capacity = file_capacity ? file_capacity * 2 : 256;
        files = xrealloc(files, file_capacity * sizeof(SourceFile));
    }
    SourceFile *file = &files[file_count++];
    file->module = xstrdup(module);
    file->path = xstrdup(path);
    file->raw = raw;
    char *source = isolated ? isolate_source(raw) : xstrdup(raw);
    file->clean = clean_source(source);
    free(source);
    if (!hash_get(&module_names, module)) hash_set(&module_names, module, (void *) 1);
    extract_declarations(file);
    if (data_mode) extract_data(file);
    extract_namespaces(file);
}

static char *key3(const char *a, const char *b, const char *c) {
    size_t length = strlen(a) + strlen(b) + strlen(c) + 3;
    char *key = xmalloc(length);
    snprintf(key, length, "%s\t%s\t%s", a, b, c);
    return key;
}

static void add_edge(const char *consumer, const char *provider, const char *kind,
                     const char *name, const char *path, int line) {
    if (!provider || !*provider || !strcmp(consumer, provider)) return;
    char *key = key3(consumer, provider, kind);
    Edge *edge = hash_get(&edge_map, key);
    if (!edge) {
        edge = calloc(1, sizeof(Edge));
        if (!edge) exit(1);
        edge->consumer = xstrdup(consumer);
        edge->provider = xstrdup(provider);
        edge->kind = xstrdup(kind);
        hash_set(&edge_map, key, edge);
        if (edge_count == edge_capacity) {
            edge_capacity = edge_capacity ? edge_capacity * 2 : 256;
            edges = xrealloc(edges, edge_capacity * sizeof(Edge *));
        }
        edges[edge_count++] = edge;
    }
    free(key);
    for (size_t i = 0; i < edge->count; i++) if (!strcmp(edge->items[i].name, name)) return;
    if (edge->count == edge->capacity) {
        edge->capacity = edge->capacity ? edge->capacity * 2 : 4;
        edge->items = xrealloc(edge->items, edge->capacity * sizeof(Evidence));
    }
    Evidence *evidence = &edge->items[edge->count++];
    evidence->name = xstrdup(name);
    evidence->path = xstrdup(path);
    evidence->line = line;
}

static Hash local_variables(SourceFile *file) {
    Hash locals;
    hash_init(&locals);
    size_t offset = 0;
    int depth = 0;
    while (file->clean[offset]) {
        char *line = next_line(file->clean, &offset);
        regmatch_t matches[6];
        if (depth > 0 && !regexec(&re_local, line, 6, matches, 0)) {
            char *name = match_text(line, matches[3]);
            hash_set(&locals, name, (void *) 1);
            free(name);
        }
        for (char *cursor = line; *cursor; cursor++) {
            if (*cursor == '{') depth++;
            else if (*cursor == '}') depth--;
        }
        free(line);
    }
    return locals;
}

static void qualified_edge(SourceFile *file, const char *name, int line) {
    const char *dot = strchr(name, '.');
    if (!dot) return;
    char *space = xstrndup(name, (size_t) (dot - name));
    const char *component = dot + 1;
    StringList *spaces = hash_get(&namespaces, space);
    StringList *components = hash_get(&owners, component);
    const char *provider = NULL;
    size_t count = 0;
    if (spaces && components) {
        for (size_t i = 0; i < spaces->count; i++) {
            if (list_contains(components, spaces->items[i])) {
                provider = spaces->items[i];
                count++;
            }
        }
    }
    if (count == 1) add_edge(file->module, provider, "qualified component", name, file->path, line);
    free(space);
}

static void collect_edges(SourceFile *file) {
    Hash locals = local_variables(file);
    size_t offset = 0;
    int line_number = 0;
    while (file->clean[offset]) {
        char *line = next_line(file->clean, &offset);
        line_number++;
        size_t line_offset = 0;
        size_t length = strlen(line);
        while (line_offset < length) {
            regmatch_t matches[2];
            if (regexec(&re_add_module, line + line_offset, 2, matches, 0)) break;
            char *name = match_text(line + line_offset, matches[1]);
            char *import = malloc(strlen(name) + 8);
            if (!import) exit(1);
            sprintf(import, "import_%s", name);
            const char *provider = sole_provider(import);
            if (provider) add_edge(file->module, provider, "Flecs import", name, file->path, line_number);
            free(import);
            free(name);
            line_offset += (size_t) matches[0].rm_eo;
        }
        const char *cursor = line;
        while (*cursor) {
            while (*cursor && !isalpha((unsigned char) *cursor) && *cursor != '_') cursor++;
            if (!*cursor) break;
            const char *start = cursor;
            while (isalnum((unsigned char) *cursor) || *cursor == '_') cursor++;
            char *name = xstrndup(start, (size_t) (cursor - start));
            if (!hash_get(&locals, name)) {
                // functions, types and macros; a global is "data": a name a local or parameter may shadow
                const char *provider = sole_provider(name);
                if (provider) add_edge(file->module, provider, "symbol", name, file->path, line_number);
                else if ((provider = sole_data_provider(name))) add_edge(file->module, provider, "data", name, file->path, line_number);
            }
            if (*cursor == '.' && (isalpha((unsigned char) cursor[1]) || cursor[1] == '_')) {
                const char *end = cursor + 1;
                while (isalnum((unsigned char) *end) || *end == '_') end++;
                char *qualified = xstrndup(start, (size_t) (end - start));
                qualified_edge(file, qualified, line_number);
                free(qualified);
            }
            free(name);
        }
        free(line);
    }
}

static void include_edges(SourceFile *file) {
    size_t clean_offset = 0;
    size_t raw_offset = 0;
    int line_number = 0;
    char cwd[PATH_MAX];
    if (!getcwd(cwd, sizeof(cwd))) exit(1);
    char *source_root = xmalloc(strlen(cwd) + 6);
    sprintf(source_root, "%s/src/", cwd);
    while (file->clean[clean_offset]) {
        char *clean = next_line(file->clean, &clean_offset);
        char *raw = next_line(file->raw, &raw_offset);
        line_number++;
        const char *cursor = clean;
        while (*cursor == ' ' || *cursor == '\t') cursor++;
        if (cursor[0] == '#' && cursor[1] && strstr(cursor, "include")) {
            regmatch_t matches[2];
            if (!regexec(&re_include, raw, 2, matches, 0)) {
                char *include = match_text(raw, matches[1]);
                char *parent = xstrdup(file->path);
                char *slash = strrchr(parent, '/');
                if (slash) *slash = 0;
                else strcpy(parent, ".");
                const char *prefixes[3] = {parent, "src", "."};
                for (int i = 0; i < 3; i++) {
                    size_t length = strlen(prefixes[i]) + strlen(include) + 2;
                    char *candidate = xmalloc(length);
                    snprintf(candidate, length, "%s/%s", prefixes[i], include);
                    char resolved[PATH_MAX];
                    if (realpath(candidate, resolved)) {
                        if (!strncmp(resolved, source_root, strlen(source_root))) {
                            const char *relative = resolved + strlen(source_root);
                            const char *end = strchr(relative, '/');
                            char *provider = end ? xstrndup(relative, (size_t) (end - relative)) : xstrdup(relative);
                            if (hash_get(&module_names, provider)) {
                                add_edge(file->module, provider, "include", include, file->path, line_number);
                            }
                            free(provider);
                        }
                        free(candidate);
                        break;
                    }
                    free(candidate);
                }
                free(include);
            }
        }
        free(clean);
        free(raw);
    }
}

static char *replace_pointer_names(char *declaration) {
    size_t offset = 0;
    while (declaration[offset]) {
        regmatch_t matches[2];
        if (regexec(&re_pointer, declaration + offset, 2, matches, 0)) break;
        char *name = match_text(declaration + offset, matches[1]);
        size_t before = offset + (size_t) matches[0].rm_so;
        size_t after = offset + (size_t) matches[0].rm_eo;
        size_t length = strlen(declaration) - (after - before) + strlen(name) + 2;
        char *result = xmalloc(length);
        memcpy(result, declaration, before);
        result[before] = ' ';
        strcpy(result + before + 1, name);
        strcpy(result + before + 1 + strlen(name), declaration + after);
        free(name);
        free(declaration);
        declaration = result;
        offset = before + 1;
    }
    return declaration;
}

static char *replace_regex_with_space(char *declaration, regex_t *regex) {
    size_t offset = 0;
    while (declaration[offset]) {
        regmatch_t match;
        if (regexec(regex, declaration + offset, 1, &match, 0)) break;
        size_t before = offset + (size_t) match.rm_so;
        size_t after = offset + (size_t) match.rm_eo;
        size_t length = strlen(declaration) - (after - before) + 2;
        char *result = xmalloc(length);
        memcpy(result, declaration, before);
        result[before] = ' ';
        strcpy(result + before + 1, declaration + after);
        free(declaration);
        declaration = result;
        offset = before + 1;
    }
    return declaration;
}

static void add_manual_error(const char *consumer, const char *path, int line, const char *name, const char *provider) {
    size_t length = strlen(consumer) + strlen(path) + strlen(name) + strlen(provider) + 96;
    char *message = xmalloc(length);
    snprintf(message, length, "%s:%d: manual cross-module extern %s (%s -> %s)", path, line, name, consumer, provider);
    if (!hash_get(&manual_error_map, message)) {
        hash_set(&manual_error_map, message, (void *) 1);
        list_add(&manual_errors, message);
        list_add(&manual_error_consumers, consumer);
    }
    free(message);
}

static void extern_edges(SourceFile *file) {
    const char *cursor = file->clean;
    while ((cursor = strstr(cursor, "extern"))) {
        if (cursor > file->clean && (isalnum((unsigned char) cursor[-1]) || cursor[-1] == '_')) {
            cursor += 6;
            continue;
        }
        const char *after = cursor + 6;
        if (!isspace((unsigned char) *after)) {
            cursor = after;
            continue;
        }
        const char *end = strpbrk(after, ";{}#");
        if (!end) break;
        if (*end != ';') {
            cursor = end + 1;
            continue;
        }
        int line = 1;
        for (const char *scan = file->clean; scan < cursor; scan++) if (*scan == '\n') line++;
        char *declaration = xstrndup(after, (size_t) (end - after));
        declaration = replace_pointer_names(declaration);
        declaration = replace_regex_with_space(declaration, &re_array);
        declaration = replace_regex_with_space(declaration, &re_parentheses);
        char *part = declaration;
        while (part) {
            char *comma = strchr(part, ',');
            if (comma) *comma = 0;
            size_t length = strlen(part);
            while (length && isspace((unsigned char) part[length - 1])) length--;
            size_t end_name = length;
            while (length && (isalnum((unsigned char) part[length - 1]) || part[length - 1] == '_')) length--;
            if (length < end_name && (isalpha((unsigned char) part[length]) || part[length] == '_')) {
                char saved = part[end_name];
                part[end_name] = 0;
                const char *provider = sole_data_provider(part + length);
                if (provider && strcmp(provider, file->module)) {
                    add_edge(file->module, provider, "extern", part + length, file->path, line);
                    add_manual_error(file->module, file->path, line, part + length, provider);
                }
                part[end_name] = saved;
            }
            part = comma ? comma + 1 : NULL;
        }
        free(declaration);
        cursor = end + 1;
    }
}

static int compare_strings(const void *left, const void *right) {
    const char *const *a = left;
    const char *const *b = right;
    return strcmp(*a, *b);
}

static int compare_edges(const void *left, const void *right) {
    const Edge *const *a = left;
    const Edge *const *b = right;
    int result = strcmp((*a)->consumer, (*b)->consumer);
    if (!result) result = strcmp((*a)->provider, (*b)->provider);
    if (!result) result = strcmp((*a)->kind, (*b)->kind);
    return result;
}

static int compare_evidence(const void *left, const void *right) {
    const Evidence *a = left;
    const Evidence *b = right;
    int result = strcmp(a->name, b->name);
    if (!result) result = strcmp(a->path, b->path);
    if (!result) result = a->line - b->line;
    return result;
}

static void print_edges(void) {
    qsort(edges, edge_count, sizeof(Edge *), compare_edges);
    for (size_t i = 0; i < edge_count; i++) {
        Edge *edge = edges[i];
        qsort(edge->items, edge->count, sizeof(Evidence), compare_evidence);
        for (size_t j = 0; j < edge->count; j++) {
            Evidence *evidence = &edge->items[j];
            printf("%s\t%s\t%s\t%s\t%s\t%d\n", edge->consumer, edge->provider, edge->kind,
                   evidence->name, evidence->path, evidence->line);
        }
    }
}

static int module_order(const StringList *order, const char *module) {
    for (size_t i = 0; i < order->count; i++) if (!strcmp(order->items[i], module)) return (int) i;
    return -1;
}

static void reachable(const char *start, Hash *visited) {
    StringList pending = {0};
    list_add(&pending, start);
    hash_set(visited, start, (void *) 1);
    for (size_t index = 0; index < pending.count; index++) {
        const char *module = pending.items[index];
        for (size_t i = 0; i < edge_count; i++) {
            Edge *edge = edges[i];
            if (strcmp(edge->consumer, module) || hash_get(visited, edge->provider)) continue;
            hash_set(visited, edge->provider, (void *) 1);
            list_add(&pending, edge->provider);
        }
    }
}

static void print_report(const char *order_path, const char *focus) {
    StringList order = {0};
    FILE *file = fopen(order_path, "r");
    if (!file) exit(1);
    char *line = NULL;
    size_t capacity = 0;
    while (getline(&line, &capacity, file) >= 0) {
        line[strcspn(line, "\r\n")] = 0;
        if (*line) list_add(&order, line);
    }
    free(line);
    fclose(file);
    qsort(edges, edge_count, sizeof(Edge *), compare_edges);
    printf("# Candidate dependencies (consumer -> provider)\n");
    for (size_t i = 0; i < edge_count; i++) {
        Edge *edge = edges[i];
        if (*focus && strcmp(focus, edge->consumer) && strcmp(focus, edge->provider)) continue;
        printf("%s -> %s [%s, %s]\n", edge->consumer, edge->provider, edge->kind,
               module_order(&order, edge->provider) > module_order(&order, edge->consumer) ? "backward" : "forward");
        qsort(edge->items, edge->count, sizeof(Evidence), compare_evidence);
        for (size_t j = 0; j < edge->count; j++) {
            Evidence *evidence = &edge->items[j];
            printf("  %s %s:%d\n", evidence->name, evidence->path, evidence->line);
        }
    }
    printf("# Candidate dependency cycles\n");
    Hash remaining;
    hash_init(&remaining);
    for (size_t i = 0; i < order.count; i++) hash_set(&remaining, order.items[i], (void *) 1);
    for (size_t i = 0; i < order.count; i++) {
        const char *module = order.items[i];
        if (!hash_get(&remaining, module)) continue;
        Hash reached;
        hash_init(&reached);
        reachable(module, &reached);
        StringList group = {0};
        for (size_t j = 0; j < order.count; j++) {
            const char *peer = order.items[j];
            if (!hash_get(&reached, peer)) continue;
            Hash reverse;
            hash_init(&reverse);
            reachable(peer, &reverse);
            if (hash_get(&reverse, module)) list_add(&group, peer);
        }
        for (size_t j = 0; j < group.count; j++) hash_set(&remaining, group.items[j], (void *) 0);
        if (group.count > 1 && (!*focus || list_contains(&group, focus))) {
            for (size_t j = 0; j < group.count; j++) printf("%s%s", j ? ", " : "", group.items[j]);
            printf("\n");
        }
    }
}

static void load_files(const char *path, int isolated) {
    FILE *list = fopen(path, "r");
    if (!list) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        exit(1);
    }
    char *line = NULL;
    size_t capacity = 0;
    while (getline(&line, &capacity, list) >= 0) {
        line[strcspn(line, "\r\n")] = 0;
        char *separator = strchr(line, '\t');
        if (!separator) continue;
        *separator = 0;
        add_file(line, separator + 1, isolated, 1);   // globals too: a module using another's global comes after it
    }
    free(line);
    fclose(list);
}

static int process_mode(int argc, char **argv);

static int run(int argc, char **argv) {
    if (argc != 4 && argc != 6 && argc != 9) {
        fprintf(stderr, "usage: module_graph FILES ISOLATED MANUAL_ERRORS [ORDER FOCUS | MODE TARGET MANIFEST IMPORTS CURRENT]\n");
        return 2;
    }
    hash_init(&owners);
    hash_init(&namespaces);
    hash_init(&data_owners);
    hash_init(&module_names);
    hash_init(&edge_map);
    hash_init(&manual_error_map);
    regexes_initialize();
    int isolated = atoi(argv[2]);
    load_files(argv[1], isolated);
    for (size_t i = 0; i < file_count; i++) {
        collect_edges(&files[i]);
        if (isolated) {
            include_edges(&files[i]);
            extern_edges(&files[i]);
        }
    }
    if (argc == 9) return process_mode(argc, argv);
    if (argc == 6) print_report(argv[4], argv[5]);
    else print_edges();
    qsort(manual_errors.items, manual_errors.count, sizeof(char *), compare_strings);
    FILE *errors = fopen(argv[3], "w");
    if (!errors) return 1;
    for (size_t i = 0; i < manual_errors.count; i++) fprintf(errors, "%s\n", manual_errors.items[i]);
    fclose(errors);
    return 0;
}

typedef struct {
    StringList dependencies;
    StringList lines;
} Declaration;

typedef struct {
    char *provider;
    char *name;
    char *path;
    int line;
} Link;

static Hash import_map;
static Hash validation_errors_set;
static StringList validation_errors;

static void add_validation_error(const char *message) {
    if (!hash_get(&validation_errors_set, message)) {
        hash_set(&validation_errors_set, message, (void *) 1);
        list_add(&validation_errors, message);
    }
}

static void add_validation_error_text(const char *path, int line, const char *message) {
    size_t length = strlen(path) + strlen(message) + 32;
    char *text = xmalloc(length);
    snprintf(text, length, "%s:%d: %s", path, line, message);
    add_validation_error(text);
    free(text);
}

static Hash load_manifest(const char *path) {
    Hash declared;
    hash_init(&declared);
    FILE *file = fopen(path, "r");
    if (!file) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        exit(1);
    }
    char *line = NULL;
    size_t capacity = 0;
    int number = 0;
    while (getline(&line, &capacity, file) >= 0) {
        number++;
        char *comment = strchr(line, '#');
        if (comment) *comment = 0;
        char *save = NULL;
        char *module = strtok_r(line, " \t\r\n", &save);
        if (!module) continue;
        if (hash_get(&declared, module)) {
            fprintf(stderr, "%s:%d: invalid module declaration: %s\n", path, number, module);
            exit(1);
        }
        if (!hash_get(&module_names, module)) {
            fprintf(stderr, "%s:%d: invalid module declaration: %s\n", path, number, module);
            exit(1);
        }
        Declaration *declaration = calloc(1, sizeof(Declaration));
        if (!declaration) exit(1);
        hash_set(&declared, module, declaration);
        char *dependency;
        while ((dependency = strtok_r(NULL, " \t\r\n", &save))) {
            if (!hash_get(&module_names, dependency)) {
                fprintf(stderr, "%s:%d: invalid module declaration: %s\n", path, number, dependency);
                exit(1);
            }
            list_add(&declaration->dependencies, dependency);
            char number_text[32];
            snprintf(number_text, sizeof(number_text), "%d", number);
            list_add(&declaration->lines, number_text);
        }
    }
    free(line);
    fclose(file);
    return declared;
}

static void load_imports(const char *path) {
    hash_init(&import_map);
    FILE *file = fopen(path, "r");
    if (!file) exit(1);
    char *line = NULL;
    size_t capacity = 0;
    while (getline(&line, &capacity, file) >= 0) {
        line[strcspn(line, "\r\n")] = 0;
        char *separator = strchr(line, '\t');
        if (!separator) continue;
        *separator = 0;
        hash_set(&import_map, line, xstrdup(separator + 1));
    }
    free(line);
    fclose(file);
}

static Link *find_link(Link *links, size_t count, const char *provider) {
    for (size_t i = 0; i < count; i++) if (!strcmp(links[i].provider, provider)) return &links[i];
    return NULL;
}

static int compare_links(const void *left, const void *right) {
    const Link *a = left;
    const Link *b = right;
    return strcmp(a->provider, b->provider);
}

static void visit_module(const char *module, Hash *declared, Hash *seen, StringList *active) {
    if (hash_get(seen, module)) return;
    hash_set(seen, module, (void *) 1);
    list_add(active, module);
    Declaration *declaration = hash_get(declared, module);
    size_t link_count = declaration ? declaration->dependencies.count : 0;
    Link *links = calloc(link_count ? link_count : 1, sizeof(Link));
    if (!links) exit(1);
    if (declaration) {
        for (size_t i = 0; i < declaration->dependencies.count; i++) {
            links[i].provider = (char *) declaration->dependencies.items[i];
            links[i].name = links[i].provider;
            links[i].path = "src/modules.h";
            links[i].line = atoi(declaration->lines.items[i]);
        }
    }
    for (size_t i = 0; i < edge_count; i++) {
        Edge *edge = edges[i];
        if (strcmp(edge->consumer, module)) continue;
        if (!strcmp(edge->kind, "data")) continue;   // a global's name may be a shadowing local: ordering only
        Link *link = find_link(links, link_count, edge->provider);
        if (!link) {
            links = xrealloc(links, (link_count + 1) * sizeof(Link));
            link = &links[link_count++];
            memset(link, 0, sizeof(Link));
            link->provider = edge->provider;
        }
        for (size_t j = 0; j < edge->count; j++) {
            Evidence *evidence = &edge->items[j];
            link->name = evidence->name;
            link->path = evidence->path;
            link->line = evidence->line;
            if (!declaration || !list_contains(&declaration->dependencies, edge->provider)) {
                size_t length = strlen(module) + strlen(edge->provider) + strlen(edge->kind) + strlen(evidence->name) + 64;
                char *message = xmalloc(length);
                snprintf(message, length, "undeclared dependency %s -> %s (%s %s)",
                         module, edge->provider, edge->kind, evidence->name);
                add_validation_error_text(evidence->path, evidence->line, message);
                free(message);
            }
        }
    }
    qsort(links, link_count, sizeof(Link), compare_links);
    for (size_t i = 0; i < link_count; i++) {
        Link *link = &links[i];
        if (list_contains(active, link->provider)) {
            size_t start = 0;
            while (strcmp(active->items[start], link->provider)) start++;
            StringList cycle = {0};
            for (size_t j = start; j < active->count; j++) list_add(&cycle, active->items[j]);
            list_add(&cycle, link->provider);
            size_t length = 64;
            for (size_t j = 0; j < cycle.count; j++) length += strlen(cycle.items[j]) + 4;
            char *message = xmalloc(length);
            strcpy(message, "circular dependency ");
            for (size_t j = 0; j < cycle.count; j++) {
                if (j) strcat(message, " -> ");
                strcat(message, cycle.items[j]);
            }
            strcat(message, " (");
            strcat(message, link->name);
            strcat(message, ")");
            add_validation_error_text(link->path, link->line, message);
            free(message);
        } else if (hash_get(declared, link->provider)) {
            visit_module(link->provider, declared, seen, active);
        } else if (declaration && list_contains(&declaration->dependencies, link->provider)) {
            size_t length = strlen(link->provider) + 48;
            char *message = xmalloc(length);
            snprintf(message, length, "missing dependency declaration for %s", link->provider);
            add_validation_error_text(link->path, link->line, message);
            free(message);
        }
    }
    free(links);
    active->count--;
}

static int validate_isolation(const char *target, Hash *declared, Hash *seen) {
    hash_init(seen);
    hash_init(&validation_errors_set);
    StringList active = {0};
    visit_module(target, declared, seen, &active);
    for (size_t i = 0; i < manual_errors.count; i++) {
        if (hash_get(seen, manual_error_consumers.items[i])) add_validation_error(manual_errors.items[i]);
    }
    if (!validation_errors.count) return 1;
    qsort(validation_errors.items, validation_errors.count, sizeof(char *), compare_strings);
    for (size_t i = 0; i < validation_errors.count; i++) fprintf(stderr, "error: %s\n", validation_errors.items[i]);
    return 0;
}

static void add_dependencies(const char *module, Hash *declared, StringList *includes) {
    if (!strcmp(module, "_") || list_contains(includes, module)) return;
    Declaration *declaration = hash_get(declared, module);
    if (declaration) {
        for (size_t i = 0; i < declaration->dependencies.count; i++) {
            add_dependencies(declaration->dependencies.items[i], declared, includes);
        }
    }
    list_add(includes, module);
}

static void generate_universe(StringList *includes, StringList *imports) {
    printf("// Generated by bsh/devops/module_deps.sh.\n\n");
    for (size_t i = 0; i < includes->count; i++) {
        const char *name = includes->items[i];
        printf("#include \"%s/_.h\"\n", name);
    }
    printf("\nvoid import_zox(ecs* world) {\n    zox_module(zox);\n");
    for (size_t i = 0; i < imports->count; i++) printf("    zox_add_module(%s);\n", imports->items[i]);
    printf("}\n\n");
}

static void hash_keys(Hash *hash, StringList *keys) {
    for (size_t i = 0; i < hash->size; i++) {
        for (HashEntry *entry = hash->buckets[i]; entry; entry = entry->next) {
            if (entry->value) list_add(keys, entry->key);
        }
    }
}

static int inferred_universe(const char *target, const char *current) {
    Hash selected;
    hash_init(&selected);
    hash_set(&selected, "_", (void *) 1);
    StringList pending = {0};
    list_add(&pending, target);
    for (size_t index = 0; index < pending.count; index++) {
        const char *module = pending.items[index];
        if (hash_get(&selected, module)) continue;
        hash_set(&selected, module, (void *) 1);
        for (size_t i = 0; i < edge_count; i++) {
            if (!strcmp(edges[i]->consumer, module)) list_add(&pending, edges[i]->provider);
        }
    }
    StringList current_includes = {0};
    StringList current_imports = {0};
    FILE *file = fopen(current, "r");
    if (!file) return 1;
    regex_t include_module;
    compile_regex(&include_module, "^#include \"([a-zA-Z_0-9]+)/_\\.[ch]\"");
    char *line = NULL;
    size_t capacity = 0;
    while (getline(&line, &capacity, file) >= 0) {
        regmatch_t matches[2];
        if (!regexec(&include_module, line, 2, matches, 0)) {
            char *module = match_text(line, matches[1]);
            if (hash_get(&selected, module)) list_add(&current_includes, module);
            free(module);
        }
        if (!regexec(&re_add_module, line, 2, matches, 0)) {
            char *name = match_text(line, matches[1]);
            list_add(&current_imports, name);
            free(name);
        }
    }
    free(line);
    fclose(file);
    StringList selected_names = {0};
    hash_keys(&selected, &selected_names);
    if (current_includes.count != selected_names.count - 1) {
        fprintf(stderr, "the module order is stale\n");
        return 1;
    }
    StringList imports = {0};
    list_add(&imports, "core");
    for (size_t i = 0; i < current_imports.count; i++) {
        const char *name = current_imports.items[i];
        if (!strcmp(name, "core")) continue;
        int found = 0;
        for (size_t j = 0; j < current_includes.count; j++) {
            const char *expected = hash_get(&import_map, current_includes.items[j]);
            if (expected && !strcmp(expected, name)) found = 1;
        }
        if (found) list_add(&imports, name);
    }
    if (imports.count != current_includes.count + 1) {
        fprintf(stderr, "the module order is stale\n");
        return 1;
    }
    generate_universe(&current_includes, &imports);
    return 0;
}

static int process_mode(int argc, char **argv) {
    (void) argc;
    const char *mode = argv[4];
    const char *target = argv[5];
    Hash declared = load_manifest(argv[6]);
    load_imports(argv[7]);
    if (!hash_get(&module_names, target)) {
        fprintf(stderr, "unknown module: %s\n", target);
        return 1;
    }
    if (!strcmp(mode, "check-isolation")) {
        if (!hash_get(&declared, target)) {
            fprintf(stderr, "%s isn't in the module order\n", target);
            return 1;
        }
        Hash seen;
        return validate_isolation(target, &declared, &seen) ? 0 : 1;
    }
    if (strcmp(mode, "universe")) return 2;
    if (hash_get(&declared, target)) {
        Hash seen;
        if (!validate_isolation(target, &declared, &seen)) return 1;
        StringList includes = {0};
        StringList imports = {0};
        add_dependencies(target, &declared, &includes);
        list_add(&imports, "core");
        for (size_t i = 0; i < includes.count; i++) {
            const char *name = hash_get(&import_map, includes.items[i]);
            if (name) list_add(&imports, name);
        }
        generate_universe(&includes, &imports);
        return 0;
    }
    return inferred_universe(target, argv[8]);
}

int main(int argc, char **argv) {
    return run(argc, argv);
}
