// printing to the terminal: zox_log, zox_logw a warning, zox_loge an error, zox_logv with --verbose only
//  - the first file of the engine, everything prints: before the types, plain C only
#pragma once

#define zox_log_lengths 512
#define APPNAME "Zoxel"
#ifdef zox_verbose
unsigned char is_verbose = 1;
#else
unsigned char is_verbose = 0;
#endif
static unsigned char is_time_log_prefixes = 1;
// NOTE: Windows colors dont work
#if !defined(zox_windows) && !defined(zox_web)
    static unsigned char zox_logs_is_colors = 1;
#else
    static unsigned char zox_logs_is_colors = 0;
#endif

void zox_log_prefix(const char*, const char*, const char*, ...);

#define zox_log_colors_reset    "\x1b[0m"
#define zox_log_colors_red      "\x1b[31m"
#define zox_log_colors_yellow   "\x1b[33m"
#ifdef zox_logs

    #define zox_log(...) \
        zox_log_prefix(NULL, "", __VA_ARGS__);

    #define zox_logw(...) \
        zox_log_prefix(zox_log_colors_yellow, "[WARNING] ", __VA_ARGS__);

    #define zox_loge(...) \
        { zox_log_errors_count++; zox_log_prefix(zox_log_colors_red, "[ERROR] ", __VA_ARGS__); }

    #define zox_log_errno(format, ...) \
        zox_log(format ": [%s]", __VA_ARGS__, strerror(errno))

    // details for debugging: only with --verbose (or a zox_verbose build), the default log stays short
    #define zox_logv(...) \
        { if (is_verbose) zox_log_prefix(NULL, "", __VA_ARGS__); }

#else
    // never run, its arguments still count as used (no unused variable warnings), the compiler drops it
    #define zox_log(...) { if (0) zox_log_prefix(NULL, "", __VA_ARGS__); }
    #define zox_logv(...) zox_log(__VA_ARGS__)
    #define zox_logw(...) zox_log(__VA_ARGS__)
    #define zox_loge(...) zox_log(__VA_ARGS__)
    #define zox_log_errno(format, ...) { }
#endif

int clear_logs() { return 0; }

// counts every logged error, tests use it to fail fast on error spam
unsigned int zox_log_errors_count = 0;

void zox_log_prefix(
    const char* color,
    const char* prefix,
    const char* format,
    ...)
{
    // build timestamp
    /*char timestamp[32];
    if (is_time_log_prefixes) {
        time_t now = time(NULL);
        struct tm t;
        localtime_r(&now, &t);
        strftime(timestamp, sizeof(timestamp), "[%H:%M:%S]", &t);
    }*/
    char timestamp[32];
    if (is_time_log_prefixes) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        struct tm t;
        localtime_r(&ts.tv_sec, &t);
        snprintf(timestamp, sizeof(timestamp),
                 "[%02d:%02d:%02d.%03ld]",
                 t.tm_hour, t.tm_min, t.tm_sec,
                 ts.tv_nsec / 1000000);
    }
    // prepend timestamp + prefix
    //  - snprintf returns what it would write, so a long line put index past the buffer, and the next
    //      write overflowed it (a stack smash, long lines crashed), index is kept inside it
    int index = 0;
    char buffer[zox_log_lengths];
    const int end = (int) sizeof(buffer) - 2;   // room for the newline
    if (zox_logs_is_colors && color) {
        index+= snprintf(buffer + index, sizeof(buffer) - index, "%s", color);
        index = index > end ? end : index;
    }
    if (is_time_log_prefixes) {
        index += snprintf(buffer + index, sizeof(buffer) - index, "%s ", timestamp);
        index = index > end ? end : index;
    }
    index += snprintf(buffer + index, sizeof(buffer) - index, "%s", prefix);
    index = index > end ? end : index;
    va_list args;
    va_start(args, format);
    index += vsnprintf(buffer + index, sizeof(buffer) - index, format, args);
    va_end(args);
    index = index > end ? end : index;
    if (zox_logs_is_colors && color) {
        index += snprintf(buffer + index, sizeof(buffer) - index, "%s", zox_log_colors_reset);
        index = index > end ? end : index;
    }
#if defined(zox_android)
    __android_log_print(ANDROID_LOG_INFO, "SDL", "%s", buffer);
#elif defined(zox_web)
    printf("%s\n", buffer);
    fflush(stdout);
#else
    snprintf(buffer + index, sizeof(buffer) - index, "\n");
    fputs(buffer, stdout);
#endif
}

// older ways, off
/*void zox_log_android(const char* format, ...) {
    char log[zox_log_lengths] = { 0 };
    va_list args;
    va_start(args, format);
    vsprintf(log, format, args); // less safe, can lead to buffer overflows
    vsnprintf(log, sizeof(log), format, args);
    va_end(args);
    __android_log_print(ANDROID_LOG_INFO, "SDL", log);
}
void zox_log__(const char* log) {
    __android_log_print(ANDROID_LOG_INFO, "SDL", log);
}*/
// #define zox_log_android(...) ((void)__android_log_print(ANDROID_LOG_INFO, "SDL", __VA_ARGS__))

/*
 * // Helper macro to count the number of arguments
const char *reset = "\x1b[0m";
const char *red = "\x1b[31m";
const char *green = "\x1b[32m";
const char *yellow = "\x1b[33m";
const char *blue = "\x1b[34m";
const char *magenta = "\x1b[35m";
const char *cyan = "\x1b[36m";

void zox_log_android(const char* msg, ...) {
    va_list a;
    va_start(a, msg);
    char msg2[zox_log_lengths] = { 0 };
    vsnprintf(msg2, sizeof(msg2), msg, a);
#ifdef log_to_file
    FILE* f = fopen("log.txt", "a");
    if (f) {
        fputs(msg2, f);
        fclose(f);
    }
#else
    fputs(green, stdout);
    fputs(msg2, stderr);
    fputs(reset, stderr);
#endif
    va_end(a);
}

void zox_log__(const char* msg) {
#ifdef log_to_file
    FILE* f = fopen("log.txt", "a");
    if (f) {
        fputs(msg, f);
        fclose(f);
    }
#else
    fputs(red, stderr);
    fputs(msg, stderr);
    fputs(reset, stderr);
#endif
}
*/
