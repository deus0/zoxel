// Two rules read from the source (doc/engine/architecture.md), each problem counted per file against a baseline
//  - ecs: a raw ecs_ name outside the flecs layer (src/_), zox_ wrappers are for that
//  - globals: a variable outside a function, or a static one inside it. State is in ECS. Not counted: tests, const tables,
//    module settings (set/) and prefabs (prefab_*)
//  - style <baseline> [--save] < files, a path a line (they are too many for a windows command line): fails for a file over its count, --save writes today's counts
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { check_ecs, check_globals, checks_count } Check;
static const char* const check_names[checks_count] = { "ecs", "globals" };

typedef struct {
    const char* path;
    int print;                      // the check whose problems are printed, -1 none
    int counts[checks_count];
} File;

static void problem(File* file, Check check, int line, const char* name, int length) {
    file->counts[check]++;
    if (file->print == (int) check) {
        printf("  %s:%d %.*s\n", file->path, line, length, name);
    }
}

static int is_word(char c) {
    return isalnum((unsigned char) c) || c == '_';
}

// comments, strings and characters blanked, lines kept; a macro's body too when macros is set
static void blank(char* text, int macros) {
    char* c = text;
    int line_start = 1;
    while (*c) {
        if (macros && line_start && *c == '#') {
            while (*c && *c != '\n') {
                if (*c == '\\' && c[1] == '\n') {
                    *c++ = ' ';
                    c++;
                } else {
                    *c++ = ' ';
                }
            }
        } else if (c[0] == '/' && c[1] == '/') {
            while (*c && *c != '\n') *c++ = ' ';
        } else if (c[0] == '/' && c[1] == '*') {
            while (*c && !(c[0] == '*' && c[1] == '/')) {
                if (*c != '\n') *c = ' ';
                c++;
            }
            if (*c) {
                c[0] = c[1] = ' ';
                c += 2;
            }
        } else if (*c == '"' || *c == '\'') {
            const char quote = *c;
            *c++ = ' ';
            while (*c && *c != quote && *c != '\n') {
                if (*c == '\\' && c[1] && c[1] != '\n') *c++ = ' ';
                *c++ = ' ';
            }
            if (*c == quote) *c++ = ' ';
        } else {
            line_start = *c == '\n' || (line_start && isspace((unsigned char) *c));
            c++;
        }
    }
}

static int has_word(const char* text, const char* end, const char* word) {
    const size_t length = strlen(word);
    for (const char* c = text; c + length <= end; c++) {
        if (!strncmp(c, word, length) && (c == text || !is_word(c[-1])) && !is_word(c[length])) return 1;
    }
    return 0;
}

static void check_ecs_names(File* file, const char* text) {
    int line = 1;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        if (!strncmp(c, "ecs_", 4) && (c == text || !is_word(c[-1]))) {
            int length = 4;
            while (is_word(c[length])) length++;
            problem(file, check_ecs, line, c, length);
            c += length - 1;
        }
    }
}

// a statement outside functions: a variable is a type and a name, up to its = or [ or end, with no parameters
static void check_statement(File* file, const char* start, const char* end, int line) {
    static const char* const skipped[] = { "typedef", "extern", "const", "return" };
    // macros before it with no ; of their own: name(..)
    for (;;) {
        while (start < end && isspace((unsigned char) *start)) line += *start++ == '\n';
        const char* c = start;
        while (c < end && is_word(*c)) c++;
        if (c == start || c >= end || *c != '(') break;
        int depth = 0;
        do {
            depth += (*c == '(') - (*c == ')');
            c++;
        } while (c < end && depth);
        start = c;
    }
    for (size_t i = 0; i < sizeof(skipped) / sizeof(skipped[0]); i++) {
        if (has_word(start, end, skipped[i])) return;
    }
    const char* stop = start;
    while (stop < end && *stop != '=' && *stop != '[' && *stop != '(') stop++;
    if (stop < end && *stop == '(') {       // a function's, or a pointer to one: type (*name)(..)
        const char* c = stop + 1;
        while (c < end && isspace((unsigned char) *c)) c++;
        if (*c != '*') return;
        const char* name = c + 1;
        for (c = name; is_word(*c); c++) {}
        problem(file, check_globals, line, name, (int) (c - name));
        return;
    }
    while (stop > start && !is_word(stop[-1])) stop--;
    const char* name = stop;
    while (name > start && is_word(name[-1])) name--;
    const char* type = start;
    while (type < end && is_word(*type)) type++;
    if (name <= type || !strncmp(name, "prefab_", 7)) return;      // one word (a macro, a struct's end), or a prefab
    problem(file, check_globals, line, name, (int) (stop - name));
}

static void check_variables(File* file, const char* text) {
    int line = 1, start_line = 1, depth = 0, parens = 0, value = 0;     // value: inside an = { .. }
    const char* start = text;
    for (const char* c = text; *c; c++) {
        line += *c == '\n';
        parens += (*c == '(') - (*c == ')');
        if (depth && !value && !strncmp(c, "static", 6) && !is_word(c[-1]) && !is_word(c[6])) {
            const char* end = strpbrk(c, ";={");
            if (end && !has_word(c, end, "const")) {
                const char* name = end;
                if (memchr(c, '[', end - c)) name = memchr(c, '[', end - c);
                while (name > c && !is_word(name[-1])) name--;
                const char* name_end = name;
                while (name > c && is_word(name[-1])) name--;
                problem(file, check_globals, line, name, (int) (name_end - name));
            }
            c += 5;
        } else if (*c == '{') {
            if (!depth) {
                value = memchr(start, '=', c - start) != NULL;
            }
            depth++;
        } else if (*c == '}') {
            depth -= depth > 0;
            if (!depth && !value && memchr(start, '(', c - start) && !has_word(start, c, "typedef")) {
                start = c + 1;      // a function's end
                start_line = line;
            }
        } else if (*c == ';' && !depth && parens <= 0) {
            const char* body = memchr(start, '{', c - start);
            if (value || !body) {
                check_statement(file, start, body ? body : c, start_line);
            }
            start = c + 1;
            start_line = line;
            value = parens = 0;
        }
    }
}

static char* read_text(const char* path) {
    FILE* in = fopen(path, "rb");
    if (!in) return NULL;
    fseek(in, 0, SEEK_END);
    const long size = ftell(in);
    rewind(in);
    char* text = calloc(size + 1, 1);
    const size_t got = fread(text, 1, size, in);
    text[got] = 0;
    fclose(in);
    return text;
}

static int read_file(File* file) {
    memset(file->counts, 0, sizeof(file->counts));
    for (int i = 0; i < checks_count; i++) {
        if (i == check_ecs ? !strncmp(file->path, "src/_/", 6) : strstr(file->path, "/set/") || strstr(file->path, "/tst/")) continue;
        char* text = read_text(file->path);
        if (!text) return 0;
        blank(text, i == check_globals);
        if (i == check_ecs) check_ecs_names(file, text);
        else check_variables(file, text);
        free(text);
    }
    return 1;
}

static int allowed(const char* baseline, Check check, const char* path) {
    char line[512], name[16], file[448];
    int count, found = 0;
    FILE* in = fopen(baseline, "r");
    while (in && !found && fgets(line, sizeof(line), in)) {
        if (sscanf(line, "%15s %447s %d", name, file, &count) == 3 && !strcmp(name, check_names[check]) && !strcmp(file, path)) {
            found = count;
        }
    }
    if (in) fclose(in);
    return found;
}

// the paths on stdin, a line each
static char** read_paths(int* count) {
    char line[512];
    char** paths = NULL;
    *count = 0;
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0]) continue;
        paths = realloc(paths, (*count + 1) * sizeof(char*));
        paths[*count] = calloc(strlen(line) + 1, 1);
        strcpy(paths[(*count)++], line);
    }
    return paths;
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const int save = argc > 2 && !strcmp(argv[2], "--save");
    int files_count;
    char** files = read_paths(&files_count);
    if (!files_count) {
        fprintf(stderr, "no files to check\n");
        return 2;
    }
    FILE* out = save ? fopen(argv[1], "w") : NULL;
    int totals[checks_count] = { 0 }, over = 0, under = 0;
    for (int check = 0; check < checks_count; check++) {
        for (int i = 0; i < files_count; i++) {
            File file = { .path = files[i], .print = -1 };
            if (!read_file(&file)) {
                fprintf(stderr, "couldn't read [%s]\n", files[i]);
                return 2;
            }
            const int count = file.counts[check];
            totals[check] += count;
            if (out && count) fprintf(out, "%s %s %d\n", check_names[check], files[i], count);
            if (save) continue;
            const int most = allowed(argv[1], (Check) check, files[i]);
            under += count < most;
            if (count > most) {
                over++;
                printf("[%s] %s has [%d], [%d] allowed:\n", check_names[check], files[i], count, most);
                file.print = check;
                read_file(&file);
            }
        }
    }
    if (out) fclose(out);
    for (int i = 0; i < files_count; i++) free(files[i]);
    free(files);
    if (under) printf("[%d] files have fewer than their baseline: bash bsh/lint/style.sh --save\n", under);
    printf("[tst] [lint_style] %s [%d] raw ecs names, [%d] globals, [%d] files over their baseline\n",
        over ? "FAILED" : "PASSED", totals[check_ecs], totals[check_globals], over);
    return over != 0;
}
