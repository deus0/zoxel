// Writes a module's public header, <module>/_.h, from its own sources.
//  usage: header src/<module> [cpp flags: -I.., -include <a lower module's _.h>..]
// Reads <module>/_.c and the files it includes from inside the module, nothing else, and keeps:
//  - preprocessor lines (#define, #if.., <system> includes) as they are
//  - types, static inline functions and static consts as they are
//  - functions as prototypes, globals as externs, statics are private and left out (a static function the header
//    uses, from an inline function or a macro, is kept as static inline)
//  - a macro call at the top (zoxc_byte(Foo);) expanded by the preprocessor, then kept by the same rules: the
//    module's sources need nothing for their header
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <unistd.h>
#ifdef _WIN32
    #include <windows.h>
#endif

typedef struct { char* data; size_t size, capacity; } text;

static void put(text* t, const char* s, size_t n) {
    if (t->size + n + 1 > t->capacity) {
        t->capacity = (t->size + n + 1) * 2;
        t->data = realloc(t->data, t->capacity);
    }
    memcpy(t->data + t->size, s, n);
    t->size += n;
    t->data[t->size] = 0;
}

static void puts_(text* t, const char* s) { put(t, s, strlen(s)); }

static char* read_file(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* s = malloc(n + 1);
    s[fread(s, 1, n, f)] = 0;
    fclose(f);
    return s;
}

static char* copy_text(const char* s, size_t n) {
    char* copy = malloc(n + 1);
    memcpy(copy, s, n);
    copy[n] = 0;
    return copy;
}

// a file's whole path with / between folders, 0 if there is no such file
static int full_path(const char* path, char* result) {
#ifdef _WIN32
    if (access(path, 0) || !_fullpath(result, path, PATH_MAX)) return 0;
    for (char* c = result; *c; c++) if (*c == '\\') *c = '/';
    return 1;
#else
    return realpath(path, result) != NULL;
#endif
}

static char module[PATH_MAX];
static char seen[4096][PATH_MAX];
static int seen_count;

// Joins the module's files into one text, each module include in its place, comments taken out
static void load(const char* path, text* out) {
    char real[PATH_MAX];
    if (!full_path(path, real)) { fprintf(stderr, "header: missing %s\n", path); exit(1); }
    for (int i = 0; i < seen_count; i++) if (!strcmp(seen[i], real)) return;
    strcpy(seen[seen_count++], real);
    char* s = read_file(real);
    char dir[PATH_MAX];
    strcpy(dir, real);
    *strrchr(dir, '/') = 0;
    for (char* p = s; *p; ) {
        if (p[0] == '/' && p[1] == '/') {
            while (*p && *p != '\n') p++;
        } else if (p[0] == '/' && p[1] == '*') {
            char* end = strstr(p + 2, "*/");
            put(out, " ", 1);
            p = end ? end + 2 : p + strlen(p);
        } else if (*p == '"' || *p == '\'') {
            char* start = p++;
            while (*p && *p != *start) p += (*p == '\\' && p[1]) ? 2 : 1;
            if (*p) p++;
            put(out, start, p - start);
        } else if (*p == '#' && (p == s || p[-1] == '\n' || isspace((unsigned char) p[-1]))) {
            // a module include is replaced by the file, other includes stay for later
            char* q = p + 1;
            while (*q == ' ' || *q == '\t') q++;
            char name[PATH_MAX], next[PATH_MAX * 2];
            if (!strncmp(q, "include", 7) && sscanf(q + 7, " \"%[^\"]\"", name) == 1) {
                snprintf(next, sizeof next, "%s/%s", dir, name);
                char next_real[PATH_MAX];
                while (*p && *p != '\n') p++;
                if (full_path(next, next_real) && !strncmp(next_real, module, strlen(module)) &&
                        next_real[strlen(module)] == '/') {
                    load(next_real, out);
                    put(out, "\n", 1);
                }
            } else if (!strncmp(q, "pragma", 6) && strstr(q, "once") && strstr(q, "once") < strchr(q, '\n')) {
                while (*p && *p != '\n') p++;
            } else {
                put(out, p++, 1);
            }
        } else {
            put(out, p++, 1);
        }
    }
    free(s);
}

static int is_word(char c) { return isalnum((unsigned char) c) || c == '_'; }

// is word w in s[0..n) on its own
static int has_word(const char* s, size_t n, const char* w) {
    size_t l = strlen(w);
    for (size_t i = 0; i + l <= n; i++) {
        if (!strncmp(s + i, w, l) && (i == 0 || !is_word(s[i - 1])) && (i + l == n || !is_word(s[i + l]))) return 1;
    }
    return 0;
}

// skips a string or char literal, or returns p
static const char* skip_literal(const char* p) {
    if (*p != '"' && *p != '\'') return p;
    char q = *p++;
    while (*p && *p != q) p += (*p == '\\' && p[1]) ? 2 : 1;
    return *p ? p + 1 : p;
}

// a declaration as an extern: initializers taken out
static void put_extern(text* out, const char* s, size_t n) {
    if (!has_word(s, n, "extern")) puts_(out, "extern ");
    int depth = 0, skipping = 0;
    for (size_t i = 0; i < n; i++) {
        const char* end = skip_literal(s + i);
        if (end != s + i) {
            if (!skipping) put(out, s + i, end - (s + i));
            i = end - s - 1;
            continue;
        }
        char c = s[i];
        // name[] = { a, b } keeps its size, [2], so sizeof works on the extern
        if (c == '[' && depth == 0 && !skipping) {
            size_t j = i + 1;
            while (j < n && isspace((unsigned char) s[j])) j++;
            const char* brace = j < n && s[j] == ']' ? memchr(s + j, '{', n - j) : NULL;
            if (brace) {
                int count = 0, inner = 0, item = 0;
                for (const char* q = brace + 1; q < s + n; q++) {
                    const char* end = skip_literal(q);
                    if (end != q) { q = end - 1; item = 1; continue; }
                    if (*q == '(' || *q == '[' || *q == '{') inner++;
                    if (*q == ')' || *q == ']' || *q == '}') { if (inner-- == 0) break; }
                    if (inner == 0 && *q == ',') { count += item; item = 0; }
                    else if (!isspace((unsigned char) *q)) item = 1;
                }
                char size[32];
                snprintf(size, sizeof size, "[%d]", count + item);
                puts_(out, size);
                i = j;
                continue;
            }
        }
        if (c == '(' || c == '[' || c == '{') depth++;
        if (c == ')' || c == ']' || c == '}') depth--;
        if (depth == 0 && c == '=' && s[i + 1] != '=') {
            while (isspace((unsigned char) out->data[out->size - 1])) out->size--;
            skipping = 1;
            continue;
        }
        if (depth == 0 && (c == ',' || c == ';')) skipping = 0;
        if (!skipping) put(out, &c, 1);
    }
    while (out->size && isspace((unsigned char) out->data[out->size - 1])) out->size--;
    if (out->data[out->size - 1] != ';') puts_(out, ";");
    puts_(out, "\n");
}


// struct { .. } name; declares a variable: a word after its last }
static int declares_variable(const char* s, size_t n) {
    const char* close = NULL;
    for (size_t i = 0; i < n; i++) if (s[i] == '}') close = s + i;
    if (!close) return 0;
    for (const char* p = close + 1; p < s + n; p++) if (is_word(*p)) return 1;
    return 0;
}

// a function definition's head: up to its body
static void put_prototype(text* out, const char* s, size_t n) {
    while (n && isspace((unsigned char) s[n - 1])) n--;
    put(out, s, n);
    puts_(out, ";\n");
}

// the macros a module defines, then each top level macro call between markers: the preprocessor expands them
static text expand_input;
static int calls;
// static functions: a static inline one is kept, a plain one if the header calls it, neither if it uses the module's
//  private state (a static variable): it's private then too
static char* statics[4096];
static char statics_name[4096][256];
static char statics_inline[4096];
static int statics_count;
static char* privates[4096];
static int privates_count;

// the names a static variable declares: each declarator's word before its [, = or end
static void add_privates(const char* s, size_t n) {
    int depth = 0;
    const char* name = NULL;
    size_t length = 0;
    for (size_t i = 0; i <= n; i++) {
        char c = i < n ? s[i] : ';';
        if (depth == 0 && is_word(c) && (i == 0 || !is_word(s[i - 1]))) {
            name = s + i;
            length = 0;
        } else if (depth == 0 && name && !length && !is_word(c)) {
            length = s + i - name;
        }
        if (c == '(' && depth == 0) { // a function pointer: (*name)
            const char* q = s + i + 1;
            while (isspace((unsigned char) *q) || *q == '*') q++;
            if (q > s + i + 1 && q[-1] == '*') {
                name = q;
                while (is_word(*q)) q++;
                length = q - name;
            }
        }
        if (c == '(' || c == '[' || c == '{') depth++;
        if (c == ')' || c == ']' || c == '}') depth--;
        if (depth == 0 && (c == ',' || c == ';' || c == '=') && name && length && privates_count < 4096) {
            privates[privates_count++] = copy_text(name, length);
            name = NULL;
            length = 0;
            while (c == '=' && i + 1 < n && !(depth == 0 && s[i + 1] == ',')) { // the initializer, to the next one
                i++;
                if (s[i] == '(' || s[i] == '[' || s[i] == '{') depth++;
                if (s[i] == ')' || s[i] == ']' || s[i] == '}') depth--;
            }
        }
    }
}

// Splits the text into preprocessor lines and top level items, writes what the header keeps of each.
//  A macro call becomes a marker (\1 index \1) for its expansion, unless this is an expansion.
static void scan(const char* s, text* out, int expansion) {
    const char* p = s;
    while (*p) {
        while (*p && isspace((unsigned char) *p)) p++;
        if (!*p) break;
        if (*p == '#') {
            const char* start = p;
            while (*p && !(*p == '\n' && p[-1] != '\\')) p++;
            const char* q = start + 1;
            while (*q == ' ' || *q == '\t') q++;
            const char* end = p;
            while (end > start && (end[-1] == ' ' || end[-1] == '\t')) end--; // not a \ line's newline
            if (strncmp(q, "include", 7) || strchr(q, '<') < strchr(q, '\n')) {
                put(out, start, end - start);
                puts_(out, "\n");
            }
            // every branch's macros: a call is expanded the same whatever the build's flags
            if (!expansion && (!strncmp(q, "define", 6) || !strncmp(q, "undef", 5))) {
                put(&expand_input, start, end - start);
                puts_(&expand_input, "\n");
            }
            continue;
        }
        const char* start = p;
        // a macro call at the top: name(args), its ; if it has one
        if (is_word(*p) && strncmp(p, "__", 2)) {
            const char* q = p;
            while (is_word(*q)) q++;
            const char* name_end = q;
            while (*q == ' ' || *q == '\t') q++;
            if (*q == '(' && !has_word(start, name_end - start, "typedef")) {
                int depth = 0;
                do {
                    const char* end = skip_literal(q);
                    if (end != q) { q = end; continue; }
                    if (*q == '(') depth++;
                    if (*q == ')') depth--;
                    q++;
                } while (*q && depth);
                const char* after = q;
                while (isspace((unsigned char) *after)) after++;
                // void (*name)(ecs*) = .. is a declaration
                if (*after == '(' || *after == '[' || *after == '=') { p = start; goto item; }
                after = q;
                while (*after == ' ' || *after == '\t') after++;
                if (*after == ';') q = after + 1;
                if (expansion) {
                    put(out, start, q - start);
                    puts_(out, "\n");
                } else {
                    char marker[64];
                    snprintf(marker, sizeof marker, "\n@zox_call %d@\n", calls);
                    puts_(&expand_input, marker);
                    put(&expand_input, start, q - start);
                    puts_(&expand_input, "\n");
                    puts_(out, "// ");
                    const char* line_end = memchr(start, '\n', q - start); // its first line
                    put(out, start, (line_end ? line_end : q) - start);
                    if (line_end) puts_(out, " ..");
                    puts_(out, "\n");
                    snprintf(marker, sizeof marker, "\1%d\1", calls++);
                    puts_(out, marker);
                }
                p = q;
                continue;
            }
        }
        item:;
        // an item: to its ; at the top, or the } closing a function's body
        int depth = 0, assigned = 0;
        const char* body = NULL;
        const char* last = NULL; // last non space char at depth 0
        for (; *p; p++) {
            const char* end = skip_literal(p);
            if (end != p) { p = end - 1; last = p; continue; }
            char c = *p;
            if (c == '#' && p > s && p[-1] == '\n' && depth > 0) {
                while (*p && !(*p == '\n' && p[-1] != '\\')) p++;
                continue;
            }
            if (c == '=' && depth == 0) assigned = 1; // (float3) { 0 } is a value, not a body
            if (c == '{' && depth == 0 && !assigned && last && *last == ')') body = p;
            if (c == '(' || c == '[' || c == '{') depth++;
            if (c == ')' || c == ']' || c == '}') depth--;
            if (depth == 0 && c == ';') { p++; break; }
            if (depth == 0 && c == '}' && body) { p++; break; }
            if (depth == 0 && !isspace((unsigned char) c)) last = p;
        }
        size_t n = p - start;
        if (n == 1 && *start == ';') continue; // the ; after a macro call ending in a function's }
        if (body) {
            size_t head = body - start;
            if (has_word(start, head, "static")) {
                if (statics_count < 4096) {
                    // its name, the word before its (
                    const char* name_end = memchr(start, '(', head);
                    while (name_end && name_end > start && isspace((unsigned char) name_end[-1])) name_end--;
                    const char* name = name_end;
                    while (name && name > start && is_word(name[-1])) name--;
                    if (name && name_end - name < 256) {
                        memcpy(statics_name[statics_count], name, name_end - name);
                        statics_name[statics_count][name_end - name] = 0;
                        statics[statics_count] = copy_text(start, n);
                        statics_inline[statics_count] = has_word(start, head, "inline");
                        char marker[32];
                        snprintf(marker, sizeof marker, "\2%d\2", statics_count++);
                        puts_(out, marker);
                    }
                }
            } else {
                put_prototype(out, start, head);
            }
        } else if (has_word(start, n, "typedef") || has_word(start, n, "extern") ||
                ((!strncmp(start, "struct", 6) || !strncmp(start, "enum", 4) || !strncmp(start, "union", 5)) &&
                !declares_variable(start, n))) {
            put(out, start, n);
            puts_(out, "\n");
        } else if (has_word(start, n, "static")) {
            if (has_word(start, n, "const") || has_word(start, n, "inline")) { put(out, start, n); puts_(out, "\n"); }
            else add_privates(start, n);
        } else {
            // a prototype stays, a global (a function pointer's too: (*name)) becomes an extern
            const char* paren = memchr(start, '(', n);
            const char* before = paren;
            while (before && before > start && isspace((unsigned char) before[-1])) before--;
            const char* after = paren ? paren + 1 : NULL;
            while (after && isspace((unsigned char) *after)) after++;
            const char* equals = memchr(start, '=', n);
            if (paren && *after != '*' && before > start && is_word(before[-1]) && (!equals || equals > paren)) {
                put(out, start, n);
                puts_(out, "\n");
            } else {
                put_extern(out, start, n);
            }
        }
    }
}

// a macro defined more than once (a branch per platform, backend) isn't expanded: the header keeps its call, and each
//  build's flags pick its definition
static void drop_variant_macros(void) {
    char* names[8192];
    int counts[8192], count = 0;
    for (const char* p = expand_input.data; p && *p; ) {
        const char* line_end = strchr(p, '\n');
        if (!line_end) line_end = p + strlen(p);
        if (!strncmp(p, "#define ", 8)) {
            const char* name = p + 8;
            while (*name == ' ') name++;
            const char* end = name;
            while (is_word(*end)) end++;
            int found = -1;
            for (int i = 0; i < count; i++) {
                if ((size_t) (end - name) == strlen(names[i]) && !strncmp(names[i], name, end - name)) found = i;
            }
            if (found < 0 && count < 8192) { names[count] = copy_text(name, end - name); counts[count++] = 1; }
            else if (found >= 0) counts[found]++;
        }
        p = *line_end ? line_end + 1 : line_end;
    }
    text kept = { 0 };
    puts_(&kept, "");
    for (const char* p = expand_input.data; p && *p; ) {
        // a directive runs on over \ line ends
        const char* line_end = p;
        while (*line_end && !(*line_end == '\n' && (line_end == p || line_end[-1] != '\\'))) line_end++;
        int drop = 0;
        if (!strncmp(p, "#define ", 8)) {
            const char* name = p + 8;
            while (*name == ' ') name++;
            const char* end = name;
            while (is_word(*end)) end++;
            for (int i = 0; i < count; i++) {
                if (counts[i] > 1 && (size_t) (end - name) == strlen(names[i]) && !strncmp(names[i], name, end - name)) drop = 1;
            }
        }
        if (!drop) put(&kept, p, line_end - p + (*line_end ? 1 : 0));
        p = *line_end ? line_end + 1 : line_end;
    }
    free(expand_input.data);
    expand_input = kept;
}

// Expands every marked macro call with the preprocessor: expanded[i] is call i's text
static char** expand_calls(int argc, char** argv) {
    char** expanded = calloc(calls + 1, sizeof(char*));
    if (!calls) return expanded;
    drop_variant_macros();
    const char* folder = getenv("TMPDIR");
    if (!folder) folder = getenv("TEMP");
    char input[PATH_MAX];
    snprintf(input, sizeof input, "%s/zox_header_%d.c", folder ? folder : "/tmp", (int) getpid());
    FILE* file = fopen(input, "wb");
    if (!file || fwrite(expand_input.data, 1, expand_input.size, file) != expand_input.size) {
        fprintf(stderr, "header: can't write %s\n", input);
        exit(1);
    }
    fclose(file);
    text command = { 0 };
    const char* cc = getenv("HOST_CC");
    puts_(&command, cc ? cc : "cc");
    puts_(&command, " -E -P -w");
    for (int i = 0; i < argc; i++) {
        puts_(&command, " \"");    // cmd.exe takes no single quotes
        puts_(&command, argv[i]);
        puts_(&command, "\"");
    }
    puts_(&command, " \"");
    puts_(&command, input);
    puts_(&command, "\"");
    FILE* pipe = popen(command.data, "r");
    text result = { 0 };
    char buffer[65536];
    size_t n;
    while ((n = fread(buffer, 1, sizeof buffer, pipe)) > 0) put(&result, buffer, n);
    int status = pclose(pipe);
    unlink(input);
    if (status) { fprintf(stderr, "header: the preprocessor failed: %s\n", command.data); exit(1); }
    for (char* p = result.data ? strstr(result.data, "@zox_call ") : NULL; p; ) {
        int index = atoi(p + 10);
        char* start = strchr(p + 10, '@') + 1;
        char* next = strstr(start, "@zox_call ");
        if (index >= 0 && index < calls) expanded[index] = copy_text(start, next ? (size_t) (next - start) : strlen(start));
        p = next;
    }
    return expanded;
}

// Puts each call's expansion in its place, and each left out static the header uses
static void resolve(const char* s, text* out, char** expanded, const char* used) {
    for (const char* p = s; *p; p++) {
        if (*p == '\1') {
            int index = atoi(p + 1);
            p = strchr(p + 1, '\1');
            if (expanded[index]) resolve(expanded[index], out, expanded, used);
        } else if (*p == '\2') {
            int index = atoi(p + 1);
            p = strchr(p + 1, '\2');
            if (used[index] && statics_inline[index]) {
                puts_(out, statics[index]);
                puts_(out, "\n");
            } else if (used[index]) {
                const char* body = statics[index];
                const char* word = strstr(body, "static");
                put(out, body, word - body + 6);
                puts_(out, " inline");
                puts_(out, word + 6);
                puts_(out, "\n");
            }
        } else {
            put(out, p, 1);
        }
    }
}

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: header src/<module> [cpp flags]\n"); return 2; }
    if (!full_path(argv[1], module)) { fprintf(stderr, "header: no module %s\n", argv[1]); return 1; }
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/_.c", argv[1]);
    text source = { 0 }, scanned = { 0 }, out = { 0 };
    puts_(&source, "");
    load(path, &source);
    puts_(&scanned, "");
    scan(source.data, &scanned, 0);
    char** expanded = expand_calls(argc - 2, argv + 2);
    // each expansion kept by the same rules, once: the statics found in them join the rest
    for (int i = 0; i < calls; i++) {
        if (!expanded[i]) continue;
        text kept = { 0 };
        puts_(&kept, "");
        scan(expanded[i], &kept, 1);
        free(expanded[i]);
        expanded[i] = kept.data;
    }
    // a left out static is kept when what the header keeps calls it, until no more are found
    // private: uses a static variable, or a private static function
    char* private_ = calloc(statics_count + 1, 1);
    for (int changed = 1; changed; ) {
        changed = 0;
        for (int i = 0; i < statics_count; i++) {
            if (private_[i]) continue;
            size_t length = strlen(statics[i]);
            for (int j = 0; j < privates_count && !private_[i]; j++) {
                if (has_word(statics[i], length, privates[j])) private_[i] = changed = 1;
            }
            for (int j = 0; j < statics_count && !private_[i]; j++) {
                if (private_[j] && strcmp(statics_name[i], statics_name[j]) && has_word(statics[i], length, statics_name[j])) {
                    private_[i] = changed = 1; // not by a variant of itself (another #if branch)
                }
            }
        }
    }
    // ZOX_HEADER_PRIVATE=1: lists the static inline functions left out for using private state
    if (getenv("ZOX_HEADER_PRIVATE")) {
        char* reach = calloc(statics_count + 1, 1);
        for (int i = 0; i < statics_count; i++) {
            if (!private_[i] || !statics_inline[i]) continue;
            printf("%s %s:", argv[1], statics_name[i]);
            // the private state it reaches, through the private functions it calls
            memset(reach, 0, statics_count + 1);
            reach[i] = 1;
            for (int changed = 1; changed; ) {
                changed = 0;
                for (int a = 0; a < statics_count; a++) {
                    if (!reach[a]) continue;
                    for (int b = 0; b < statics_count; b++) {
                        if (!reach[b] && private_[b] && has_word(statics[a], strlen(statics[a]), statics_name[b])) {
                            reach[b] = changed = 1;
                        }
                    }
                }
            }
            for (int j = 0; j < privates_count; j++) {
                for (int a = 0; a < statics_count; a++) {
                    if (reach[a] && has_word(statics[a], strlen(statics[a]), privates[j])) { printf(" %s", privates[j]); break; }
                }
            }
            printf("\n");
        }
    }
    char* used = calloc(statics_count + 1, 1);
    for (int i = 0; i < statics_count; i++) used[i] = statics_inline[i] && !private_[i];
    for (int changed = 1; changed; ) {
        changed = 0;
        text kept = { 0 };
        puts_(&kept, "");
        resolve(scanned.data, &kept, expanded, used);
        for (int i = 0; i < statics_count; i++) {
            if (!used[i] && !private_[i] && has_word(kept.data, kept.size, statics_name[i])) used[i] = changed = 1;
        }
        free(kept.data);
    }
    puts_(&out, "// Generated by bsh/devops/header.c from this module's sources: edit those, not this.\n#pragma once\n\n");
    resolve(scanned.data, &out, expanded, used);
    snprintf(path, sizeof path, "%s/_.h", argv[1]);
    char* old = read_file(path);
    if (old && !strcmp(old, out.data)) return 0;
    // written whole then moved in place, so a build running beside this one never reads half a header
    char temporary[PATH_MAX + 32];
    snprintf(temporary, sizeof temporary, "%s.%d", path, (int) getpid());
    FILE* f = fopen(temporary, "wb");
    if (!f) { fprintf(stderr, "header: can't write %s\n", temporary); return 1; }
    fwrite(out.data, 1, out.size, f);
    fclose(f);
#ifdef _WIN32
    // windows' rename doesn't replace a file
    return MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING) ? 0 : 1;
#else
    return rename(temporary, path) ? 1 : 0;
#endif
}
