#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char byte;
typedef struct { int unused; } ecs;

#define zox_malloc(size) malloc(size)
#define zox_realloc(ptr, size) realloc(ptr, size)
#define zox_free(ptr) free(ptr)
#define zox_loge(...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)

static int checks;
static int failures;

void zox_tst_check(byte condition, const char* format, ...) {
    checks++;
    if (condition) {
        return;
    }
    failures++;
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
}

#include "../../src/base/collections/macros/dynamic_array.c"
zoxel_dynamic_array(int)
create_array_d_has(int)
#include "../../src/collections/tst/dynamic_arrays.c"

int main(void) {
    zox_tst_dynamic_arrays_check(NULL);
    if (failures) {
        fprintf(stderr, "[tst] [lint_base] FAILED [%i/%i]\n", failures, checks);
        return 1;
    }
    printf("[tst] [lint_base] PASSED [%i] checks\n", checks);
    return 0;
}
