/*
 * +------------------------------------------------------+
 * | Zox Module: Poly Models (models submodule)           |
 * |                                                      |
 * |  Low poly meshes from a seed: rocks                  |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  - no voxels: triangles, each its own colour, for the lit material (doc/modules/models.md)
 */
#include "fun/rock.c"
#include "ins/rock.c"
#ifdef zox_tests
#include "tst/rock.c"
#endif

void import_poly_models(ecs* world) {
    zox_module(poly_models);
#ifdef zox_tests
    zox_tsts_poly_models();
#endif
}
