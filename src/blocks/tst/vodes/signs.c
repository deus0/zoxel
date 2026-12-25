// tst: sign_use, the player rewords a sign (vodes/signs), on the test level (its player, camera and canvas), block voxes on
//  - the realm's two sign models have a board where their words go
//  - a sign saying "Old" stood near the player: used (block_use, as the alternative trigger does) its window opens, its
//    field focused, its words in it, the player looting (its mouse let go, its controls off)
//  - typed and submitted (Enter): the sign says both, on its board too, its window gone, the player playing again
//  - used again and typed, its window closed: its words as they were
//  - run: bash bsh/tst.sh sign_use
#define zox_tst_suse_direction 1


static inline void zox_tst_suse_says(ecs* world, const zox_tst_sign* s, entity terrain, const char* expected) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, s->base, &local);
    char words[sign_words_max + 1];
    get_block_data_words(zox_get(chunk, BlockDatas), local, words, sizeof(words));
    zox_tst_check(!strcmp(words, expected), "the sign says [%s], not [%s]", words, expected);
    zox_tst_check(block_data_direction(get_block_data(zox_get(chunk, BlockDatas), local)) == zox_tst_suse_direction, "its turn was lost");
    const entity vox = terrain_vode_at(world, terrain, s->base);
    zox_tst_swords_says(world, zox_valid(vox) ? zox_get_link(world, vox, SignTextLink) : 0, expected);
}

// the game's two sign models: solid behind each corner of their words' board (SignBoardPosition), clear in front of it
static inline void zox_tst_suse_model(ecs* world, entity realm, entity tag) {
    const entity block = zox_tst_fplace_block(world, realm, tag);
    const entity model = zox_get_link(world, block, ModelLink);
    if (!zox_valid(model) || !zox_has(model, VoxelNode)) {
        zox_tst_check(0, "[%s] has no model", zox_get_name(block));
        return;
    }
    const float3 board = zox_getv(block, SignBoardPosition);
    const float2 size = zox_getv(block, SignBoardSize);
    const byte depth = zox_getv(model, NodeDepth);
    const float length = octree_size(depth);
    for (byte i = 0; i < 4; i++) {
        const byte3 front = { (0.5f + (i & 1 ? 0.45f : -0.45f) * size.x) * length,
            (0.5f + board.y + (i & 2 ? 0.45f : -0.45f) * size.y) * length, (0.5f + board.z) * length };
        const byte3 behind = { front.x, front.y, front.z - 1 };
        const VoxelNode* voxels = zox_get(model, VoxelNode);
        zox_tst_check(getv_VoxelNode(voxels, depth, behind) && !getv_VoxelNode(voxels, depth, front),
            "[%s]'s board isn't at [%i %i %i] of [%.0f]", zox_get_name(block), front.x, front.y, front.z, length);
    }
}

byte zox_tst_sign_use_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity player = zox_get_link(world, character, PlayerLink);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_parent(world, terrain);
    zox_tst_sign* s = zox_tst_sign_state(world, player);
    if (!s) {
        return 0;
    }
    const entity window = zox_get_link(world, player, SignWindowLink);
    const entity field = zox_valid(window) ? zox_get_link(world, window, SignFieldLink) : 0;
    if (s->stage == 0) {
        zox_tst_waiting = "air for a sign";
        if (zox_tst_vode_place(world, character, zox_id(BlockSign), zox_tst_suse_direction, &s->base)) {
            zox_tst_sign_next(s, 1);
        }
        return s->frames > 600;
    }
    if (s->stage == 1) {
        zox_tst_waiting = "the sign placed, its block vox spawned";
        if (!zox_valid(terrain_vode_at(world, terrain, s->base))) {
            return s->frames > 600;
        }
        zox_tst_suse_model(world, realm, zox_id(BlockSign));
        zox_tst_suse_model(world, realm, zox_id(BlockSignMounted));
        sign_reword(world, terrain, s->base, "Old");
        zox_tst_chest_stand(world, character, s->base, 2);
        zox_tst_check(block_use(world, character, terrain, realm, s->base), "the sign wasn't used");
        zox_tst_sign_next(s, 2);
        return 0;
    }
    if (s->stage == 2 || s->stage == 4) {
        zox_tst_waiting = "its window open, its field focused";
        if (!zox_valid(field) || input_field_focus != field || s->frames < 5) {
            return s->frames > 600;
        }
        char* value = input_field_value(world, field);
        const char* expected = s->stage == 2 ? "Old" : "Old Mill";
        zox_tst_check(!strcmp(value, expected), "its field starts as [%s], not [%s]", value, expected);
        free(value);
        zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_looting && !zox_tst_chest_mouse_lock(world, player) &&
            zox_has(character, DisableMovement), "open, the player still plays: state [%i] mouse lock [%i]",
            zox_getv(player, PlayerState), zox_tst_chest_mouse_lock(world, player));
        input_field_type(world, " Mill");
        if (s->stage == 2) {
            zox_add(field, TextInputSubmitted);
        } else {
            const entity close = zox_get_child_by_id_recursive(world, window, zox_id(CloseButton));
            zox_tst_check(zox_valid(close), "its window has no close button");
            (*zox_getv(close, ClickEvent))(world, (ClickEventData) { .clicker = player, .clicked = close });
        }
        zox_tst_sign_next(s, s->stage + 1);
        return 0;
    }
    zox_tst_waiting = "its window gone, the player playing";
    if (zox_valid(window) || zox_getv(player, PlayerState) != zox_player_state_playing || s->frames < 5) {
        return s->frames > 600;
    }
    zox_tst_suse_says(world, s, terrain, "Old Mill");
    zox_tst_check(!input_field_focus && zox_tst_chest_mouse_lock(world, player) == 1 && !zox_has(character, DisableMovement),
        "shut, the player isn't let go: mouse lock [%i]", zox_tst_chest_mouse_lock(world, player));
    if (s->stage == 5) {
        return 1;
    }
    block_use(world, character, terrain, realm, s->base);
    zox_tst_sign_next(s, 4);
    return 0;
}

void zox_tst_sign_use_check(ecs* world) {
    const byte stage = zox_tst_sign_stage(world, zox_get_link(world, zox_tst_player_character(world), PlayerLink));
    zox_tst_check(stage == 5, "stopped at stage [%i]", stage);
}
