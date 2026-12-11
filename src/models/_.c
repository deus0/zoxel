/*
 * +------------------------------------------------------------------+
 * | Zox Module: Models                                               |
 * |                                                                  |
 * |  Meshes - Parts - Nodes - Generation                             |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *
 * Nodes for Processing Voxes
 *
 *      - Fill Shape
 *      - Add Shape
 *      - Remove Shape
 *      - Outline
 *      - Add Noise
 *
 *      Used By:
 *          - Terrain, Voxes (Blocks), Characters, Biomes
 *
 *  TODO:
 *
 *      - Refactor old models into nodegraphs
 *      - Link Nodegraphs to realm - have them deleted after
 *      - Add Shape Information to fill
 *      - Create model size, which the octree can just divide higher for
 *      - Add Shape Type, Shape Size, to our Fill Nodes
 *      - Refactor: Load Vox Files into ModelLinks
 *      - Refactor: Vox Generation use Nodes / NodeGraphs
 *      - Can we Refactor ModelLinks from Rendering to here
 *
*/
byte zox_dbg_model_nodes = 0;
byte zox_block_outlines = 1;
#define zox_model_node_none 0
#define zox_model_node_colors 1
#define zox_model_node_fill 2
#define zox_model_node_paint 3
#define zox_model_node_size 4
#define zox_model_node_box 5     // a fill as a box from a corner, voxel 0 cuts air (a shirt's neck)
#define zox_model_node_sprinkle 6    // Count seeded dots of its voxel in the air on a surface (crumbs, sprinkles)
#define zox_model_node_speckle 7     // Count seeded spots painted on a surface (chocolate chips, freckles)
#define zox_model_node_wfc 8         // a new model from a source model's patches (wave function collapse, eve/wfc.c)
#define zox_model_node_end 9
#define zox_model_node_mutate 10      // the model's colours mutated by its seed (eve/mutate.c)
#define zox_model_node_traces 11      // Count circuit traces of its voxel over the model's surface (eve/traces.c)
#define zox_model_node_leds 12        // lights chasing along the box's 12 edges, a step a frame (eve/leds.c)
#define zox_model_node_rune 13        // a seeded rune on its core through each face's middle, on active frames (eve/rune.c)
#define zox_model_node_hollow 14      // a box in MaskOctree, its visible inside cut away leaving NodeThickness
#define zox_model_node_fill_shape 15  // fill boxes from its Shape3Link, a Shape3Union or scaled shape output

#include "dat/_.c"
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "gen/_.c"
#include "io/_.c"
#include "ins/files.c"
#include "sys/_.c"
#include "eve/_.c"
#include "generation/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void dispose_models(ecs *world, void *ctx) {
    dispose_files_voxes(world);
}

static void process_launch_models(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "models"), argv)) {
            process_arguments_voxes(world, argv, 3);
        }
    }
}

void import_models(ecs* world) {
    zox_module(models);
    zox_launch_help("Game",
        "        --nominivoxes       no block voxes (--noblockvoxes)\n");
    zox_module_dispose(dispose_models);
    zox_components_models(world);
    zox_systems_models(world);
    zox_systems_models_generation(world);
    zox_events_models(world);
    spawn_prefabs_models(world);
    spawn_file_type_voxes(world);
    zox_on_add(vox_file_initialize_event, [none] models.VoxFile, [none] core.Initialize);
    zox_on_add(vox_file_register_event, [none] models.VoxFile, [none] saves.Loaded);
    static const char* launch_args[] = { "--noblockvoxes", "--nominivoxes" };
    spawn_launch_args(world, zox_lookup(world, "models"), launch_args, 2);
    zox_on_add(process_launch_models, [none] args.ArgInvoke);
#ifdef zox_tests
    zox_tsts_models();
    zox_tsts_models_gpu(world);
#endif
}
