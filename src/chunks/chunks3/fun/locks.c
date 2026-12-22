// Octree locks: a reader locks an octree around walking it, as writes can open or close (free) its nodes
//  - see doc/thread_safety.md, readers and writers can share an op (no barrier between them)
//  - one at a time, or several with zox_lock_voxel_trees (address order, no deadlocks)
//  - the spinlock isn't reentrant: never lock one you hold

// an entity's octree lock, NULL if it has none
static inline spinlock* zox_octree_lock(ecs* world, entity e) {
    if (!zox_valid(e) || !zox_has(e, VoxelNodeLock)) {
        return NULL;
    }
    return &(zox_getm(e, VoxelNodeLock)->value);
}

static inline void zox_octree_lock_begin(spinlock* lock) {
    if (lock) {
        spin_lock(lock);
    }
}

static inline void zox_octree_lock_end(spinlock* lock) {
    if (lock) {
        spin_unlock(lock);
    }
}

// a chunk's and its 6 neighbors' locks, for zox_lock_voxel_trees
static inline void zox_octree_neighbor_locks(ecs* world, const ChunkNeighbors* neighbors, spinlock** locks) {
    for (byte i = 0; i < 6; i++) {
        locks[i] = neighbors ? zox_octree_lock(world, neighbors->value[i]) : NULL;
    }
}

// TODO: Only generate sides at target depth
static inline byte zox_lock_voxel_trees(
    spinlock* root_lock,
    spinlock** neighbor_locks,
    spinlock** locked_locks)
{
    byte count = 0;
    if (root_lock) {
        locked_locks[count++] = root_lock;
    }
    for (byte i = 0; i < 6; i++) {
        spinlock* lock = neighbor_locks[i];
        if (!lock) {
            continue;
        }
        byte duplicate = 0;
        for (byte j = 0; j < count; j++) {
            if (locked_locks[j] == lock) {
                duplicate = 1;
                break;
            }
        }
        if (!duplicate) {
            locked_locks[count++] = lock;
        }
    }
    // Deterministic ordering.
    for (byte i = 1; i < count; i++) {
        spinlock* lock = locked_locks[i];
        uintptr_t key = (uintptr_t) lock;
        byte j = i;
        while (j > 0 &&
            (uintptr_t) locked_locks[j - 1] > key)
        {
            locked_locks[j] = locked_locks[j - 1];
            j--;
        }
        locked_locks[j] = lock;
    }
    for (byte i = 0; i < count; i++) {
        spin_lock(locked_locks[i]);
    }
    return count;
}

static inline void zox_unlock_voxel_trees(
    spinlock** locked_locks,
    byte count)
{
    for (byte i = count; i > 0; i--) {
        spin_unlock(locked_locks[i - 1]);
    }
}
