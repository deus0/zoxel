// texture graphs' cases, drawn before (the old generators, refs in tst/ref) and after (their graphs, tst texture_graphs)
typedef struct {
    const char* name;
    byte kind;          // zox_tst_tex_*
    int2 size;
    byte thickness;
    byte corner;
    int seed;
} ZoxTstTextureCase;

#define zox_tst_tex_frame 0
#define zox_tst_tex_icon 1
#define zox_tst_tex_arrow 2
#define zox_tst_tex_plus 3
#define zox_tst_tex_water 4
#define zox_tst_tex_cases 15
static const color zox_tst_tex_fill = { 155, 155, 155, 144 };
static const color zox_tst_tex_outline = { 155, 88, 45, 200 };
static const color zox_tst_tex_water_fill = { 40, 110, 200, 170 };

static const ZoxTstTextureCase zox_tst_tex_cases_list[zox_tst_tex_cases] = {
    { "frame_32", zox_tst_tex_frame, { 32, 32 }, 1, 1 },
    { "frame_button", zox_tst_tex_frame, { 96, 32 }, 4, 8 },
    { "frame_window", zox_tst_tex_frame, { 160, 96 }, 4, 8 },
    { "frame_12", zox_tst_tex_frame, { 12, 12 }, 1, 0 },
    { "icon_48", zox_tst_tex_icon, { 48, 48 }, 4 },
    { "icon_33", zox_tst_tex_icon, { 33, 33 }, 2 },
    { "arrow_8", zox_tst_tex_arrow, { 8, 8 }, 1 },
    { "arrow_16", zox_tst_tex_arrow, { 16, 16 }, 1 },
    { "arrow_24", zox_tst_tex_arrow, { 24, 24 }, 2 },
    { "plus_12", zox_tst_tex_plus, { 12, 12 }, 1 },
    { "plus_16", zox_tst_tex_plus, { 16, 16 }, 2 },
    { "plus_21", zox_tst_tex_plus, { 21, 21 }, 1 },
    { "water_16", zox_tst_tex_water, { 16, 16 }, 0, 0, 7 },
    { "water_32", zox_tst_tex_water, { 32, 32 }, 0, 0, 666 },
    { "frame_64", zox_tst_tex_frame, { 64, 64 }, 2, 4 },
};

// its pixels' count (water: every frame, one under the other)
static int zox_tst_tex_length(const ZoxTstTextureCase* c) {
    return c->size.x * c->size.y * (c->kind == zox_tst_tex_water ? zox_water_frames : 1);
}

static int2 zox_tst_tex_image_size(const ZoxTstTextureCase* c) {
    return (int2) { c->size.x, c->size.y * (c->kind == zox_tst_tex_water ? zox_water_frames : 1) };
}

static char* zox_tst_tex_ref_path(const ZoxTstTextureCase* c) {
    char* path = malloc(256);
    snprintf(path, 256, "../../src/textures/tst/ref/%s.bmp", c->name);  // from bin/<build>/, as tests run
    return path;
}
