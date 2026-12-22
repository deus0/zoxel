// A sign's words, drawn on its board: a 3D text on a canvas3 laid on it, turned with its block, a child of its block vox
//  (it spawns and goes with it), behind walls as the world is
#define sign_canvas_height 128          // its board's height in pixels, its width by its board's shape
#define sign_canvas_margin 8            // pixels its words keep off its edges
#define sign_font_max 36
#define sign_font_min 4
#define sign_font_resolution 32         // its glyph map's, one for every sign
#define sign_text_lift 0.01f            // of a block, off its board
#define sign_text_fade ((float2) { 12, 16 })    // metres: whole to, gone at (DistanceFade), too small to read past it

// words wrapped into text (size bytes) at the biggest font that fits them on a board, in pixels; returns the font
byte sign_text_fit(const char* words, int2 board, char* text, int size) {
    for (byte font = sign_font_max;; font--) {
        snprintf(text, size, "%s", words);
        text_wrap(text, board.x / font);
        int lines = 1, column = 0, columns = 0;
        for (const char* c = text; *c; c++) {
            column = *c == '\n' ? 0 : column + 1;
            lines += *c == '\n';
            columns = int_max(columns, column);
        }
        if (font == sign_font_min || (columns * font <= board.x && lines * (font + default_line_padding) <= board.y)) {
            return font;
        }
    }
}

static inline entity spawn_sign_text(ecs* world, entity vox, entity block, float scale, byte direction, int2 size, const char* text,
    byte font)
{
    float3 face = zox_getv(block, SignBoardPosition);
    face.z += sign_text_lift;
    const float4 turn = block_direction_rotation(direction);
    face = float4_rotate_float3(turn, face);
    const entity canvas = spawn_canvas3(world, prefab_canvas3, float3_add(zox_getv(vox, Position3D), float3_scale(face, scale)),
        zox_getv(block, SignBoardSize).y * scale, size);
    zox_remove(canvas, ElementBillboard);
    zox_setv(canvas, Rotation3D, turn);
    zox_add(canvas, DisableParentTransform);
    zox_add(canvas, RayThrough);
    zox_setv(canvas, DistanceFade, sign_text_fade);
    zox_set_parent_non_fragment(world, canvas, vox);
    const color ink = zox_getv(block, FontFillColor);
    const entity e = spawn_text(world, prefab_text3_mapped, canvas, int2_zero, float2_centre, font, zox_alignment_centre,
        byte2_zero, text, ink, ink);
    zox_setv(e, LayoutSize, size);
    zox_setv(e, TextResolution, sign_font_resolution);
    return e;
}

// a sign's words drawn as its block data has them: its text spawned with its vox, changed as it's reworded
void sign_draw(ecs* world, entity vox) {
    const entity block = zox_get_link(world, vox, BlockLink);
    const entity chunk = zox_get_link(world, vox, ChunkLink);
    const entity terrain = zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
    if (!zox_valid(block) || !zox_has(block, SignBoardSize) || !zox_valid(terrain) || !zox_has(chunk, BlockDatas)) {
        return;
    }
    const BlockDatas* datas = zox_get(chunk, BlockDatas);
    const byte3 local = zox_getv(vox, VoxelLocalPosition);
    char words[block_data_words_max + 1], text[block_data_words_max + 1];
    get_block_data_words(datas, local, words, sizeof(words));
    const float2 board = zox_getv(block, SignBoardSize);
    const int2 size = { sign_canvas_height * board.x / board.y, sign_canvas_height };
    const byte font = sign_text_fit(words, int2_sub(size, int2_single(sign_canvas_margin * 2)), text, sizeof(text));
    const entity old = zox_get_link(world, vox, SignTextLink);
    if (zox_valid(old)) {
        zox_setv(old, TextFontSize, font);
        set_entity_text(world, old, text);
    } else if (words[0]) {
        zox_set_link(world, vox, SignTextLink, spawn_sign_text(world, vox, block,
            get_chunk_scale(zox_getv(chunk, NodeDepth), zox_getv(terrain, NodeDepth), zox_getv(terrain, BlockScale)),
            block_data_direction(get_block_data(datas, local)), size, text, font));
    }
}
