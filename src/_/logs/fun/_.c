#include "../interface.c"
// log implementation
#include "prefix.c"

int clear_logs() { return 0; }

// counts every logged error, tests use it to fail fast on error spam
unsigned int zox_log_errors_count = 0;
