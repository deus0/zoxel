// tst: quadtrees, pure logic tests for src/collections/quadtrees (no terrain, no gpu)
//  - checked against a dense byte array reference, so any walk/set/reduce bug shows as a mismatch
//  - registered by import_quadtrees
//  - every test is ready on the first frame, they never wait for the game

// same layout as the quadtree nodes: children ptr first, value right after it
typedef struct {
    void* ptr;
    byte value;
} TstQuad;

zox_quadtree_functions(TstQuad, 0)

#define zox_tst_quad_depth 4
#define zox_tst_quad_size (1 << zox_tst_quad_depth)
#define zox_tst_quad_cells (zox_tst_quad_size * zox_tst_quad_size)

// deterministic, so a failure reproduces
uint zox_tst_quad_seed = 0;

static inline uint zox_tst_quad_rand() {
    uint x = zox_tst_quad_seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    zox_tst_quad_seed = x;
    return x;
}

static inline int zox_tst_quad_index(byte2 p) {
    return p.x + p.y * zox_tst_quad_size;
}

static inline byte2 zox_tst_quad_position(int i) {
    return (byte2) {
        i % zox_tst_quad_size,
        i / zox_tst_quad_size
    };
}

byte zox_tst_quadtrees_ready(ecs* world) {
    (void) world;
    return 1;
}

// --- quadtree_set_get: random sets against a dense byte reference ---
void zox_tst_quadtree_set_get_check(ecs* world) {
    (void) world;
    zox_tst_quad_seed = 1234;
    TstQuad root;
    create_TstQuad(&root);
    byte reference[zox_tst_quad_cells] = { 0 };
    for (byte i = 0; i < 30; i++) {
        byte2 p = {
            zox_tst_quad_rand() % zox_tst_quad_size,
            zox_tst_quad_rand() % zox_tst_quad_size
        };
        byte value = zox_tst_quad_rand() % 256;
        set_TstQuad(&root, zox_tst_quad_depth, p, value);
        reference[zox_tst_quad_index(p)] = value;
    }
    for (int i = 0; i < zox_tst_quad_cells; i++) {
        byte2 p = zox_tst_quad_position(i);
        zox_tst_check(getv_TstQuad(&root, zox_tst_quad_depth, p) == reference[i],
            "cell [%i] reads [%i], reference is [%i]", i,
            getv_TstQuad(&root, zox_tst_quad_depth, p), reference[i]);
    }
    collapse_TstQuad(&root);
    zox_tst_check(!root.ptr, "collapse didn't close the root");
}

// --- quadtree_arrays: flat array round trip, a uniform corner reduces the tree ---
void zox_tst_quadtree_arrays_check(ecs* world) {
    (void) world;
    byte values[zox_tst_quad_cells] = { 0 };
    for (byte y = 0; y < 4; y++) {
        for (byte x = 0; x < 4; x++) {
            values[x + y * zox_tst_quad_size] = 7;
        }
    }
    TstQuad root;
    create_TstQuad(&root);
    from_array_TstQuad(&root, zox_tst_quad_depth, values);
    byte back[zox_tst_quad_cells];
    to_array_TstQuad(&root, zox_tst_quad_depth, back);
    for (int i = 0; i < zox_tst_quad_cells; i++) {
        zox_tst_check(back[i] == values[i],
            "round trip cell [%i] is [%i], expected [%i]", i, back[i], values[i]);
    }
    size_t count = count_nodes_TstQuad(&root);
    zox_tst_check(count < 21, "the corner block didn't reduce, [%i] nodes left", (int) count);
    collapse_TstQuad(&root);
    zox_tst_check(!root.ptr, "collapse didn't close the root");
}

// --- quadtree_reduce: a uniform array becomes a single node ---
void zox_tst_quadtree_reduce_check(ecs* world) {
    (void) world;
    byte values[zox_tst_quad_cells];
    for (int i = 0; i < zox_tst_quad_cells; i++) {
        values[i] = 5;
    }
    TstQuad root;
    create_TstQuad(&root);
    from_array_TstQuad(&root, zox_tst_quad_depth, values);
    zox_tst_check(count_nodes_TstQuad(&root) == 1,
        "a uniform array left [%i] nodes, expected 1", (int) count_nodes_TstQuad(&root));
    zox_tst_check(getv_TstQuad(&root, zox_tst_quad_depth, (byte2) { 3, 9 }) == 5,
        "the collapsed tree doesn't read its value");
}

// --- quadtree_clone: a deep copy outlives the original's collapse ---
void zox_tst_quadtree_clone_check(ecs* world) {
    (void) world;
    zox_tst_quad_seed = 4242;
    byte values[zox_tst_quad_cells];
    for (int i = 0; i < zox_tst_quad_cells; i++) {
        values[i] = zox_tst_quad_rand() % 256;
    }
    TstQuad root;
    create_TstQuad(&root);
    from_array_TstQuad(&root, zox_tst_quad_depth, values);
    TstQuad copy;
    create_TstQuad(&copy);
    clone_TstQuad(&copy, &root);
    collapse_TstQuad(&root);
    byte back[zox_tst_quad_cells];
    to_array_TstQuad(&copy, zox_tst_quad_depth, back);
    for (int i = 0; i < zox_tst_quad_cells; i++) {
        zox_tst_check(back[i] == values[i],
            "cloned cell [%i] is [%i], expected [%i]", i, back[i], values[i]);
    }
    collapse_TstQuad(&copy);
    zox_tst_check(!root.ptr && !copy.ptr, "collapse didn't close the roots");
}

#include "packed.c"
#include "packed_quadtree_has.c"

void zox_tsts_quadtrees(ecs* world) {
    const double timeout = 30;
    zox_tst_add("quadtree_set_get", zox_tst_quadtrees_ready, zox_tst_quadtree_set_get_check, timeout);
    zox_tst_add("quadtree_arrays", zox_tst_quadtrees_ready, zox_tst_quadtree_arrays_check, timeout);
    zox_tst_add("quadtree_reduce", zox_tst_quadtrees_ready, zox_tst_quadtree_reduce_check, timeout);
    zox_tst_add("quadtree_clone", zox_tst_quadtrees_ready, zox_tst_quadtree_clone_check, timeout);
    zox_tst_add("packed_quadtree", zox_tst_quadtrees_ready, zox_tst_packed_quadtree_check, timeout);
    zox_tst_add("packed_quadtree_memory", zox_tst_quadtrees_ready, zox_tst_packed_quadtree_memory_check, timeout);
    zox_tst_add("packed_quadtree_has", zox_tst_quadtrees_ready, zox_tst_packed_quadtree_has_check, timeout);
    zox_tst_set_setup("packed_quadtree_has", NULL, 1);
}