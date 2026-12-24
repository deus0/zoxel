// tst: ao_corners, corner shadows: compute_ao_factor_27 (fun/ao27.c) gives the darkness the dat names (dat/_.c)
//  - 0 0 0 is ao_no_neighbors; 1 0 0, 0 1 0 and 0 0 1 are ao_small_darkness
//  - 1 0 1 and 0 1 1 are ao_edge_darkness; 1 1 0 and 1 1 1 are ao_corner_darkness
//  - swapping the two sides gives the same factor for all 8 triples
//  - run: bash bsh/tst.sh ao_corners

// |got - want| without math.h
static float ao_gap(float got, float want) { return got > want ? got - want : want - got; }

// a factor shown x10000 so a check can say [%i]
#define ao_shown(x) ((int) ((x) * 10000))

static void zox_tst_ao_corners_check(ecs* world) {
    (void) world;
    const float ao_eps = 0.0001f;
    zox_tst_check(ao_gap(compute_ao_factor_27(0, 0, 0), ao_no_neighbors) <= ao_eps,
        "0 0 0 gave [%i], not ao_no_neighbors", ao_shown(compute_ao_factor_27(0, 0, 0)));
    zox_tst_check(ao_gap(compute_ao_factor_27(1, 0, 0), ao_small_darkness) <= ao_eps,
        "1 0 0 gave [%i], not ao_small_darkness", ao_shown(compute_ao_factor_27(1, 0, 0)));
    zox_tst_check(ao_gap(compute_ao_factor_27(0, 1, 0), ao_small_darkness) <= ao_eps,
        "0 1 0 gave [%i], not ao_small_darkness", ao_shown(compute_ao_factor_27(0, 1, 0)));
    zox_tst_check(ao_gap(compute_ao_factor_27(0, 0, 1), ao_small_darkness) <= ao_eps,
        "0 0 1 gave [%i], not ao_small_darkness", ao_shown(compute_ao_factor_27(0, 0, 1)));
    zox_tst_check(ao_gap(compute_ao_factor_27(1, 0, 1), ao_edge_darkness) <= ao_eps,
        "1 0 1 gave [%i], not ao_edge_darkness", ao_shown(compute_ao_factor_27(1, 0, 1)));
    zox_tst_check(ao_gap(compute_ao_factor_27(0, 1, 1), ao_edge_darkness) <= ao_eps,
        "0 1 1 gave [%i], not ao_edge_darkness", ao_shown(compute_ao_factor_27(0, 1, 1)));
    zox_tst_check(ao_gap(compute_ao_factor_27(1, 1, 0), ao_corner_darkness) <= ao_eps,
        "1 1 0 gave [%i], not ao_corner_darkness", ao_shown(compute_ao_factor_27(1, 1, 0)));
    zox_tst_check(ao_gap(compute_ao_factor_27(1, 1, 1), ao_corner_darkness) <= ao_eps,
        "1 1 1 gave [%i], not ao_corner_darkness", ao_shown(compute_ao_factor_27(1, 1, 1)));
    int swap_bad = 0;
    for (byte s1 = 0; s1 < 2; s1++) {
        for (byte s2 = 0; s2 < 2; s2++) {
            for (byte c = 0; c < 2; c++) {
                swap_bad += ao_gap(compute_ao_factor_27(s1, s2, c), compute_ao_factor_27(s2, s1, c)) > ao_eps;
            }
        }
    }
    zox_tst_check(!swap_bad, "swapping the sides changed the factor for [%i] of 8 triples", swap_bad);
}

static byte zox_tst_ao_corners_ready(ecs* world) { (void) world; return 1; }
