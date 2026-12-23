#define zox_upload_texture 1
// textures
#define zox_texture_none 0
#define zox_texture_dirt 1
#define zox_texture_grass 2
#define zox_texture_sand 3
#define zox_texture_stone 4
#define zox_texture_obsidian 5
#define zox_texture_graybox 220
// special modes
#define zox_texture_mode_default 0
#define zox_texture_mode_graybox 1
#define zox_texture_mode_flat 2       // its fill colour alone, no noise or edge (texture_graph_fill): tests' holes show
// pipelines
// settings
#define texture_noise_amount 24     // a noise texture's channels within this of its fill
#define texture_graybox_color (color) { 125, 125, 125, 255 }
const double noise_animation_speed = 0.5;
byte texture_mode = 0;
