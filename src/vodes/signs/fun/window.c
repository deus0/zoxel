#define sign_window_columns 16      // its field's least width, in characters

// puts a character to rewording the sign at block (from a worker too: deferred), sign_use_system does the rest
void sign_use(ecs* world, entity character, int3 block) {
    zox_set(character, SignUseBlock, { block });
    zox_add(character, SignUse);
}

// shuts the window of the sign a player rewords, its words as they were
void sign_close(ecs* world, entity player) {
    const entity window = zox_get_link(world, player, SignWindowLink);
    zox_set_link(world, player, SignWindowLink, 0);
    if (zox_valid(window)) {
        if (input_field_focus && input_field_focus == zox_get_link(world, window, SignFieldLink)) {
            input_field_unfocus(world);
        }
        if (!zox_has(window, UIClosing)) {
            ui_pop_out(world, window);
        }
    }
    block_window_ends(world, player);
}

// keeps what's typed in it, then shuts it
static inline void sign_confirm(ecs* world, entity player) {
    const entity window = zox_get_link(world, player, SignWindowLink);
    const entity terrain = zox_get_link(world, zox_get_link(world, player, CharacterLink), TerrainLink);
    if (zox_valid(window) && zox_valid(terrain)) {
        char* words = input_field_value(world, zox_get_link(world, window, SignFieldLink));
        sign_reword(world, terrain, zox_getv(window, SignUseBlock), words);
        free(words);
    }
    sign_close(world, player);
}

void on_confirmed_sign(ecs* world, ClickEventData event) {
    sign_confirm(world, event.clicker);
}

void on_cancelled_sign(ecs* world, ClickEventData event) {
    sign_close(world, event.clicker);
}

// the window a player rewords the sign at block in: its words to type over, a button to keep them; its close button or
//  walking off leaves them
static inline entity spawn_sign_window(ecs* world, entity player, int3 block, const char* words) {
    const byte font = zox_huds_element_font_size * ui_scale;
    SpawnListElement elements[] = {
        { .type = list_element_type_input, .text = words },
        { .type = list_element_type_button, .text = "Write", .on_click = { &on_confirmed_sign } },
    };
    entity rows[2];
    const entity e = spawn_window_list(world, prefab_window, player, "Sign", zox_huds_header_font_size * ui_scale, font,
        (ClickEvent) { &on_cancelled_sign }, 1, 0, sign_window_columns * font, zox_alignment_centre, zox_huds_window_anchor,
        byte2_single(zox_huds_list_padding * ui_scale), rows, elements, 2, 2).x;
    zox_add(e, SignWindow);
    zox_setv(e, SignUseBlock, block);
    zox_set_link(world, e, PlayerLink, player);
    zox_set_link(world, e, SignFieldLink, rows[0]);
    zox_add(rows[0], TextInputSubmit);
    zox_setv(rows[0], TextInputMax, sign_words_max);
    zox_set_link(world, player, SignWindowLink, e);
    return e;
}

// a player's character using a sign (SignUse): its window, if none is open
static inline void sign_use_open(ecs* world, entity e) {
    zox_remove(e, SignUse);
    const entity player = zox_get_link(world, e, PlayerLink);
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(player) || !zox_valid(terrain) || zox_valid(zox_get_link(world, player, SignWindowLink))) {
        return;
    }
    const int3 block = zox_getv(e, SignUseBlock);
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!chunk || !zox_has(chunk, BlockDatas)) {
        return;
    }
    char words[block_data_words_max + 1];
    get_block_data_words(zox_get(chunk, BlockDatas), local, words, sizeof(words));
    spawn_sign_window(world, player, block, words);
    block_window_begins(world, player, e);
}
