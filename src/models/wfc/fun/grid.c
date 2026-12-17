// Wave function collapse (the overlapping model, in 3D): new voxel grids made from a source's patches (2 or 3 a side)
//  - a patch is a window of the source (air around it), the cell it's placed on gets its voxel at -offset (on a side
//      of 3 its middle, of 2 its lower end)
//  - two patches can be neighbours if they overlap: shifted a voxel, the slab they share is the same
//  - the least sure cell takes a patch (weighted by how often it's in the source), its neighbours lose the patches
//      that can't touch it, and so on, until every cell is sure; a contradiction starts again on the next seed
//  - grids are x fastest: x + y * size.x + z * size.x * size.y, y is up
//  - rules (wfc_rule_*) shape it: air outside the box, a floor, mirrored on x, one piece, anchored, shaped, feet
//  - 3 a side keeps the source's details but one small source can only make itself, 2 recombines it; chooks use
//      2 wide and 3 tall (wfc_patch_size), so a leg sees it goes on up (at 2 tall a leg could end in air like a toe)
#define wfc_guide_accents 1
#define wfc_guide_volume 2
#define wfc_anchor_slack 0.2f
#define wfc_shape_bias 1000
#define wfc_tries 24
// tries with all of the feet: a seed that fits made it on its first or second, the rest fit none (a foot stretched
//  wider than the source's patches make), 22 more contradictions cost 20x its time (tst perf_wfc), less of the feet next
#define wfc_feet_tries 2
// tries in a row that lose a feature before it's given up: made without the features rule, still wfc (a pengu's side
//  markings fit no 12 wide box: 72 tries, then the source stretched, 2.3s)
#define wfc_feature_tries 12
#define wfc_n_max 3
#define wfc_patch_size (int3) { 2, 3, 2 }    // the nodes' patches

typedef struct {
    const byte* grid;
    int3 size;
} wfc_sample;

typedef struct {
    byte strength, scale, sensitivity, anchor, variation;
    byte structure_weight;
} wfc_feature_settings;

typedef struct {
    byte levels, scale, strength, variation;
} wfc_hierarchy_settings;

typedef struct {
    uint cluster;
    byte score, flags, support, mirror_axes;
} wfc_feature_cell;

typedef struct {
    wfc_feature_cell* cells;
    int count;
    byte symmetry[3];
    int3 low, high;
} wfc_discovery;

typedef struct {
    const byte* source;
    int3 source_size;
    int3 n;             // a patch's sides, 2 or 3
    int3 offset;        // a patch's corner from its cell, -(n - 1) / 2
    int volume;         // n.x * n.y * n.z
    int middle;         // the index of its cell's voxel
    int count;
    int words;          // uint64_t a bitset of patches
    byte* voxels;       // volume a patch, x + y * n.x + z * n.x * n.y
    float* weights;
    byte* floor;        // placed on the source's lowest solid row
    byte rare[256];     // a voxel under a tenth of the source's: its features (eyes, a beak, a comb)
    int floor_y;
    wfc_sample geometry[2];
    byte geometry_count;
    int blend_pin[2];
    byte preserve_accents;
    byte constrain_volume;
    byte base;
    wfc_discovery discovery;
    wfc_feature_settings feature_settings;
    float* place;       // 6 a patch: the lowest and highest share of the source's box it's placed on, per axis
    int* slab_lo[3];    // the id of a patch's lower slab on an axis (its side less the top layer)
    int* slab_hi[3];    // and its upper (less the bottom layer)
    int slabs[3];
    uint64_t* with_lo[3];   // a bitset per slab id: the patches whose lower slab it is
    uint64_t* with_hi[3];   // and whose upper slab it is
} wfc_patches;

static byte wfc_get(const byte* grid, int3 size, int x, int y, int z) {
    if (x < 0 || y < 0 || z < 0 || x >= size.x || y >= size.y || z >= size.z) {
        return 0;
    }
    return grid[x + y * size.x + z * size.x * size.y];
}
