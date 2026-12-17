// Keep the solver optimized in debug builds as well.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("O2")
#endif
#include "grid.c"
#include "patch_keys.c"
#include "compatibility.c"
#include "patches.c"
#include "constraints.c"
#include "propagation.c"
#include "guide.c"
#include "clusters.c"
#include "discovery.c"
#include "features.c"
#include "shape_mask.c"
#include "collapse.c"
#include "generate.c"
#include "hierarchy.c"
#include "projection.c"
#include "volume.c"
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#include "pair.c"
