// A named part of a system's work, timed (test builds; nothing in others): zox_profile_part(name) times the rest of its
//  block, every thread's runs summed; each phase's report lists the parts, ms and runs a frame (doc/howto/profiling.md)
//  - for what a system's span can't split: which step of a big system is the slow one, kept in the code, no counters
//    added then taken out again
//  - name is a plain word, one part each (i.e. zox_profile_part(transition_collect))
typedef struct {
    const char* name;
    ulong total;    // microseconds, all frames
    uint runs;
} zox_profile_part_t;
#define zox_profile_parts_max 128
extern zox_profile_part_t zox_profile_parts[zox_profile_parts_max];
extern int zox_profile_parts_count;

// a part's index, added the first time it's seen (once a part: a static keeps it)
static inline int zox_profile_part_index(const char* name) {
    static int lock = 0;
    while (__atomic_exchange_n(&lock, 1, __ATOMIC_ACQUIRE)) { }
    int index = -1;
    for (int i = 0; i < zox_profile_parts_count && index < 0; i++) {
        if (!strcmp(zox_profile_parts[i].name, name)) {
            index = i;
        }
    }
    if (index < 0 && zox_profile_parts_count < zox_profile_parts_max) {
        index = zox_profile_parts_count;
        zox_profile_parts[index] = (zox_profile_part_t) { .name = name };
        __atomic_store_n(&zox_profile_parts_count, zox_profile_parts_count + 1, __ATOMIC_RELEASE);
    }
    __atomic_store_n(&lock, 0, __ATOMIC_RELEASE);
    return index;
}

typedef struct {
    int index;
    ulong begin;
} zox_profile_part_guard;

static inline void zox_profile_part_close(const zox_profile_part_guard* guard) {
    if (guard->index >= 0) {
        __atomic_fetch_add(&zox_profile_parts[guard->index].total, zox_span_now() - guard->begin, __ATOMIC_RELAXED);
        __atomic_fetch_add(&zox_profile_parts[guard->index].runs, 1, __ATOMIC_RELAXED);
    }
}

#ifdef zox_tests
#define zox_profile_part(name)\
    static int name##_part = -2;\
    if (name##_part == -2) {\
        name##_part = zox_profile_part_index(#name);\
    }\
    __attribute__((cleanup(zox_profile_part_close))) const zox_profile_part_guard name##_part_guard = {\
        name##_part, zox_span_now() }
#else
#define zox_profile_part(name)
#endif

zox_profile_part_t zox_profile_parts[zox_profile_parts_max];
int zox_profile_parts_count = 0;
