// Octree locks: a reader locks an octree around walking it, as writes can open or close (free) its nodes
//  - see doc/engine/thread_safety.md, readers and writers can share an op (no barrier between them)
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

// the same to only read it: readers share an octree, a writer waits for them all
static inline void zox_octree_read_begin(spinlock* lock) {
    if (lock) {
        spin_lock_read(lock);
    }
}

static inline void zox_octree_read_end(spinlock* lock) {
    if (lock) {
        spin_unlock_read(lock);
    }
}

// a chunk's and its 6 neighbors' locks, for zox_lock_voxel_trees and zox_read_voxel_trees
static inline void zox_octree_neighbor_locks(ecs* world, const ChunkNeighbors* neighbors, spinlock** locks) {
    for (byte i = 0; i < 6; i++) {
        locks[i] = neighbors ? zox_octree_lock(world, neighbors->value[i]) : NULL;
    }
}

// a lock added to a list, once (none is ever taken twice): how many it holds then
static inline int zox_octree_locks_add(spinlock** locks, int count, spinlock* lock) {
    if (!lock) {
        return count;
    }
    for (int i = 0; i < count; i++) {
        if (locks[i] == lock) {
            return count;
        }
    }
    locks[count] = lock;
    return count + 1;
}

// several locks in address order: threads that take more than one never wait for each other
//  - each once in the list
static inline void zox_octree_locks_sort(spinlock** locks, int count) {
    for (int i = 1; i < count; i++) {
        spinlock* lock = locks[i];
        int j = i;
        while (j > 0 && (uintptr_t) locks[j - 1] > (uintptr_t) lock) {
            locks[j] = locks[j - 1];
            j--;
        }
        locks[j] = lock;
    }
}

// several octrees read at once, beside their other readers
static inline void zox_octree_locks_read_begin(spinlock** locks, int count) {
    zox_octree_locks_sort(locks, count);
    for (int i = 0; i < count; i++) {
        spin_lock_read(locks[i]);
    }
}

static inline void zox_octree_locks_read_end(spinlock** locks, int count) {
    for (int i = count; i > 0; i--) {
        spin_unlock_read(locks[i - 1]);
    }
}

// TODO: Only generate sides at target depth
// a chunk's and its neighbors' locks, each once: how many
static inline byte zox_voxel_trees_locks(
    spinlock* root_lock,
    spinlock** neighbor_locks,
    spinlock** locked_locks)
{
    int count = zox_octree_locks_add(locked_locks, 0, root_lock);
    for (byte i = 0; i < 6; i++) {
        count = zox_octree_locks_add(locked_locks, count, neighbor_locks[i]);
    }
    return (byte) count;
}

static inline byte zox_lock_voxel_trees(
    spinlock* root_lock,
    spinlock** neighbor_locks,
    spinlock** locked_locks)
{
    const byte count = zox_voxel_trees_locks(root_lock, neighbor_locks, locked_locks);
    zox_octree_locks_sort(locked_locks, count);
    for (byte i = 0; i < count; i++) {
        spin_lock(locked_locks[i]);
    }
    return count;
}

// the same to only read them, let go with zox_octree_locks_read_end
static inline byte zox_read_voxel_trees(
    spinlock* root_lock,
    spinlock** neighbor_locks,
    spinlock** locked_locks)
{
    const byte count = zox_voxel_trees_locks(root_lock, neighbor_locks, locked_locks);
    zox_octree_locks_read_begin(locked_locks, count);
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
