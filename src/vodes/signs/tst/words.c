// tst: sign_words, a sign's words drawn on its board (fun/words.c), in an air chunk (air_chunk.c, no player)
//  - every length fits its board, no word cut; a short one bigger than a long one
//  - a hung sign spawned with words in its block data: its text on its board, flat on it, wrapped, no billboard
//  - reworded (sign_reword): its data and its text both changed, its turn kept, its chunk to save; reworded to nothing its
//    text is empty; one spawned without words has no text till it has some
//  - dug, its text goes with it
//  - run: bash bsh/tst.sh sign_words
#define zox_tst_swords_direction 1
static const byte3 zox_tst_swords_at[2] = { { 4, 4, 4 }, { 4, 4, 8 } };     // with words, without
#define zox_tst_swords_first "The Old Mill of Orla"

static inline entity zox_tst_swords_vox(ecs* world, entity chunk, byte i) {
    const byte3 at = zox_tst_swords_at[i];
    return terrain_vode_at(world, zox_tst_world_terrain, zox_tst_splace_block(world, chunk, (int3) { at.x, at.y, at.z }));
}

// its text drawn, its lines as one, against what it should say
static inline void zox_tst_swords_says(ecs* world, entity text, const char* words) {
    char* drawn = zox_valid(text) ? get_zext_text(zox_get(text, TextData)) : NULL;
    for (char* c = drawn; c && *c; c++) {
        *c = *c == '\n' ? ' ' : *c;
    }
    zox_tst_check(drawn && !strcmp(drawn, words), "its text says [%s], not [%s]", drawn ? drawn : "none", words);
    free(drawn);
}

static inline void zox_tst_swords_fits() {
    const int2 board = { 224, 128 };
    char text[sign_words_max + 1];
    byte short_font = 0, long_font = 0;
    for (int length = 1; length <= sign_words_max; length++) {
        char words[sign_words_max + 1];
        for (int i = 0; i < length; i++) {
            words[i] = i % 7 == 6 ? ' ' : 'a';
        }
        words[length] = 0;
        const byte font = sign_text_fit(words, board, text, sizeof(text));
        int column = 0, widest = 0, lines = 1;
        for (const char* c = text; *c; c++) {
            column = *c == '\n' ? 0 : column + 1;
            lines += *c == '\n';
            widest = int_max(widest, column);
        }
        zox_tst_check(widest * font <= board.x && lines * font <= board.y, "[%i] characters don't fit: [%i] x [%i] at [%i]", length,
            widest, lines, font);
        short_font = length == 4 ? font : short_font;
        long_font = font;
    }
    zox_tst_check(short_font > long_font && long_font >= 12, "fonts [%i] and [%i]", short_font, long_font);
}

byte zox_tst_sign_words_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    const entity terrain = zox_tst_world_terrain;
    zox_tst_sign* s = zox_tst_sign_state(world, zox_tst_world_realm);
    if (!s) {
        return 0;
    }
    const entity block = zox_tst_air_block(world, zox_id(BlockSignMounted));
    if (s->stage == 0) {
        zox_tst_swords_fits();
        zox_setv(block, SignBoardPosition, ((float3) { 0, 0, -6.0f / 16 }));
        zox_setv(block, SignBoardSize, ((float2) { 14.0f / 16, 8.0f / 16 }));
        zox_setv(block, FontFillColor, color_black);
        // its voxel straight in, as generation writes one, its words with it
        BlockDatas* datas = zox_getm(chunk, BlockDatas);
        for (byte i = 0; i < 2; i++) {
            set_block_data_words(datas, zox_tst_swords_at[i], 1 + zox_tst_swords_direction, i ? "" : zox_tst_swords_first);
            set_VoxelNode(zox_getm(chunk, VoxelNode), zox_getv(chunk, NodeDepth), zox_tst_swords_at[i], zox_getv(block, BlockIndex));
        }
        zox_add(chunk, VoxelNodeDirty);
        zox_tst_sign_next(s, 1);
        return 0;
    }
    const entity vox = zox_tst_swords_vox(world, chunk, 0), blank = zox_tst_swords_vox(world, chunk, 1);
    const entity text = zox_valid(vox) ? zox_get_link(world, vox, SignTextLink) : 0;
    if (s->stage == 1) {
        zox_tst_waiting = "the signs' block voxes, their text meshed";
        if ((!zox_valid(text) || !zox_valid(blank) || !zox_get(text, MeshVertices)->length) && s->frames < 300) {
            return 0;
        }
        zox_tst_swords_says(world, text, zox_tst_swords_first);
        zox_tst_check(!zox_valid(zox_get_link(world, blank, SignTextLink)), "a sign without words has a text");
        const entity canvas = zox_get_parent(world, text);
        const float scale = zox_getv(terrain, BlockScale);
        const float3 off = float3_scale(float3_sub(zox_getv(canvas, Position3D), zox_getv(vox, Position3D)), 1 / scale);
        // turned a quarter its front is +x: its board's face is 6 of 16 back from the middle
        zox_tst_check(float3_distance(off, (float3) { -6.0f / 16 + sign_text_lift, 0, 0 }) < 0.001f, "its text is [%.3f %.3f %.3f] from its middle",
            off.x, off.y, off.z);
        const float3 front = float4_rotate_float3(zox_getv(canvas, Rotation3D), float3_forward);
        zox_tst_check(front.x > 0.99f && !zox_has(canvas, ElementBillboard), "its text faces [%.2f %.2f %.2f]", front.x, front.y, front.z);
        s->text = text;
        zox_remove(chunk, Edited);
        const int3 at = zox_tst_splace_block(world, chunk, (int3) { 4, 4, 4 });
        zox_tst_check(sign_reword(world, terrain, at, "Gone Fishing"), "the sign wasn't reworded");
        zox_tst_check(!sign_reword(world, terrain, (int3) { at.x + 1, at.y, at.z }, "Air"), "air was reworded");
        sign_reword(world, terrain, zox_tst_splace_block(world, chunk, (int3) { 4, 4, 8 }), "Here");
        zox_tst_sign_next(s, 2);
        return 0;
    }
    if (s->frames < 10) {
        return 0;
    }
    if (s->stage == 2) {
        char words[sign_words_max + 1];
        get_block_data_words(zox_get(chunk, BlockDatas), zox_tst_swords_at[0], words, sizeof(words));
        zox_tst_check(!strcmp(words, "Gone Fishing"), "its data says [%s]", words);
        zox_tst_check(block_data_direction(get_block_data(zox_get(chunk, BlockDatas), zox_tst_swords_at[0])) == zox_tst_swords_direction,
            "reworded, its turn was lost");
        zox_tst_check(zox_has(chunk, Edited), "its chunk isn't to save");
        zox_tst_check(text == s->text, "reworded, its text isn't the same one");
        zox_tst_swords_says(world, text, "Gone Fishing");
        zox_tst_swords_says(world, zox_get_link(world, blank, SignTextLink), "Here");
        sign_reword(world, terrain, zox_tst_splace_block(world, chunk, (int3) { 4, 4, 8 }), "");
        zox_tst_splace_queue(world, chunk, zox_tst_swords_at[0], 0);
        zox_tst_sign_next(s, 3);
        return 0;
    }
    zox_tst_waiting = "the dug sign's text gone";
    if (zox_valid(s->text) && s->frames < 300) {
        return 0;
    }
    zox_tst_check(!zox_valid(s->text), "dug, its text stayed");
    const entity blank_text = zox_get_link(world, blank, SignTextLink);
    zox_tst_check(zox_valid(blank_text) && !zox_get(blank_text, TextData)->length, "reworded to nothing, it still says something");
    return 1;
}

void zox_tst_sign_words_check(ecs* world) {
    const byte stage = zox_tst_sign_stage(world, zox_tst_world_realm);
    zox_tst_check(stage == 3, "stopped at stage [%i]", stage);
}
