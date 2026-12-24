// tst: spinlock_threads, a lock's readers share it and a writer has it alone (fun/spinlock_inline.c)
//  - two read locks held at once, then a writer once both are let go
//  - a world of its own with 4 workers on one lock: a write adds to two counts, a read finds them the same, and none is
//      lost by the end
//  - run: bash bsh/tst.sh spinlock_threads
#define zox_tst_spinlock_workers 4
#define zox_tst_spinlock_rounds 40000   // a worker's, every 8th a write
static spinlock zox_tst_spinlock;
static volatile int zox_tst_spinlock_counts[2];
static int zox_tst_spinlock_torn[zox_tst_spinlock_workers];
zox_tag(ZoxTstSpinlock);

static void zox_tst_spinlock_system(iter* it) {
    int torn = 0;
    for (int i = 0; i < it->count * zox_tst_spinlock_rounds; i++) {
        if (i % 8) {
            spin_lock_read(&zox_tst_spinlock);
            torn += zox_tst_spinlock_counts[0] != zox_tst_spinlock_counts[1];
            spin_unlock_read(&zox_tst_spinlock);
        } else {
            spin_lock(&zox_tst_spinlock);
            zox_tst_spinlock_counts[0]++;
            zox_tst_spinlock_counts[1]++;
            spin_unlock(&zox_tst_spinlock);
        }
    }
    zox_tst_spinlock_torn[ecs_stage_get_id(it->world)] += torn;
}

void zox_tst_spinlock_threads_check(ecs* zox_world) {
    (void) zox_world;
    spinlock_init(&zox_tst_spinlock);
    spin_lock_read(&zox_tst_spinlock);
    spin_lock_read(&zox_tst_spinlock);      // it would wait here for ever if readers didn't share
    spin_unlock_read(&zox_tst_spinlock);
    spin_unlock_read(&zox_tst_spinlock);
    spin_lock(&zox_tst_spinlock);
    spin_unlock(&zox_tst_spinlock);
    ecs* world = ecs_init();
    ecs_set_threads(world, zox_tst_spinlock_workers);
    zoxd_tag(ZoxTstSpinlock);
    ecs_system(world, {
        .entity = ecs_entity(world, { .name = "zox_tst_spinlock_system" }),
        .phase = EcsOnUpdate,
        .query.terms = { { .id = zox_id(ZoxTstSpinlock) } },
        .callback = zox_tst_spinlock_system,
        .multi_threaded = 1
    });
    for (int i = 0; i < zox_tst_spinlock_workers; i++) {
        ecs_add_id(world, ecs_new(world), zox_id(ZoxTstSpinlock));
    }
    ecs_progress(world, 0);
    ecs_fini(world);
    int torn = 0;
    for (int i = 0; i < zox_tst_spinlock_workers; i++) {
        torn += zox_tst_spinlock_torn[i];
    }
    const int writes = zox_tst_spinlock_workers * zox_tst_spinlock_rounds / 8;
    zox_tst_check(!torn, "[%i] reads saw a write half done", torn);
    zox_tst_check(zox_tst_spinlock_counts[0] == writes && zox_tst_spinlock_counts[1] == writes,
        "the writers counted [%i] and [%i], not [%i]", zox_tst_spinlock_counts[0], zox_tst_spinlock_counts[1], writes);
}
