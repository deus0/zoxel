// tst: map_look, what a map view shows (map_view_look): round its player, or a big map panned and zoomed off them
//  - unpanned: its middle the player's block (snapped to its blocks a texel), its texels and blocks a texel as given
//  - scrolled 20 right and 10 up (2 pixels a texel): its middle 10 and 5 texels' blocks over (flipped as maps are)
//  - zoomed out to a half: twice the blocks, at twice the blocks a texel; zoomed in 2: half the blocks, at a block a
//    texel, half the texels (each twice the size)
static byte zox_tst_map_look_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_map_look_check(ecs* world) {
    (void) world;
    const int2 player = { 100, 50 }, view = int2_single(128);
    const int sx = zox_maps_flip_x ? -1 : 1, sz = zox_maps_flip_z ? -1 : 1;
    MapLook look = map_view_look(player, 2, int2_single(64), view, 1, int2_zero);
    zox_tst_check(int2_equals(look.centre, player) && look.blocks_per_texel == 2 && int2_equals(look.texels, int2_single(64)),
        "unpanned it shows [%i %i] at [%i] blocks a texel [%i] across, not the player's block at 2, 64", look.centre.x,
        look.centre.y, look.blocks_per_texel, look.texels.x);
    look = map_view_look(player, 2, int2_single(64), view, 1, (int2) { 20, 10 });
    zox_tst_check(look.centre.x == player.x + 20 * sx && look.centre.y == player.y - 10 * sz,
        "scrolled [20 10] its middle moved [%i %i] blocks, not [%i %i]", look.centre.x - player.x, look.centre.y - player.y,
        20 * sx, -10 * sz);
    look = map_view_look(player, 2, int2_single(64), view, 0.5f, int2_zero);
    zox_tst_check(look.blocks_per_texel == 4 && int2_equals(look.texels, int2_single(64)), "zoomed out to a half it's [%i] blocks a texel [%i] across",
        look.blocks_per_texel, look.texels.x);
    look = map_view_look(player, 1, int2_single(64), view, 2, int2_zero);
    zox_tst_check(look.blocks_per_texel == 1 && int2_equals(look.texels, int2_single(32)), "zoomed in 2 it's [%i] blocks a texel [%i] across, not 1, 32",
        look.blocks_per_texel, look.texels.x);
}

// tst: map_pan, a big map's view panned and zoomed by the real system (map_view_system), map_pixel's fixture
//  - pannable (as the menu map's view): first drawn round the player's block
//  - scrolled 2 texels right: redrawn 2 blocks over (flipped as maps are), its land the same land shifted 2
//  - zoomed out to a half: drawn at 2 blocks a texel
static byte zox_tst_map_pan_stage = 0;
static color zox_tst_map_pan_before[zox_tst_mp_texels];
static int2 zox_tst_map_pan_first;

byte zox_tst_map_pan_ready(ecs* world) {
    zox_tst_progress(zox_tst_map_pan_stage);
    const entity view = zox_tst_mp_view;
    if (zox_tst_map_pan_stage == 0) {
        zox_tst_mp_spawn(world);
        zox_add(zox_tst_mp_view, ListPannable);
        zox_setv(zox_tst_mp_view, ListZoom, 1);
        zox_setv(zox_tst_mp_view, ListScrollX, 0);
        zox_setv(zox_tst_mp_view, ListScrollY, 0);
        zox_tst_map_pan_stage = 1;
        return 0;
    }
    if (zox_tst_map_pan_stage == 1) {
        zox_tst_waiting = "the pannable map drawn";
        if (!zox_getv(view, MapDrawnWhole)) {
            return 0;
        }
        zox_tst_map_pan_first = zox_getv(view, MapDrawnAt);
        memcpy(zox_tst_map_pan_before, zox_get(view, TextureData)->value, sizeof(zox_tst_map_pan_before));
        zox_setv(view, ListScrollX, 2);     // a texel a pixel: a bare view's size is its texels
        zox_tst_map_pan_stage = 2;
        return 0;
    }
    const int sx = zox_maps_flip_x ? -1 : 1;
    if (zox_tst_map_pan_stage == 2) {
        zox_tst_waiting = "the panned map redrawn";
        if (int2_equals(zox_getv(view, MapDrawnAt), zox_tst_map_pan_first)) {
            return 0;
        }
        const int2 drawn = zox_getv(view, MapDrawnAt);
        zox_tst_check(drawn.x == zox_tst_map_pan_first.x + 2 * sx && drawn.y == zox_tst_map_pan_first.y,
            "scrolled 2 texels it's drawn round [%i %i], not 2 blocks over from [%i %i]", drawn.x, drawn.y,
            zox_tst_map_pan_first.x, zox_tst_map_pan_first.y);
        const TextureData* data = zox_get(view, TextureData);
        int mismatched = 0;
        for (int y = 0; y < zox_tst_mp_side; y++) {
            for (int x = 0; x + 2 < zox_tst_mp_side; x++) {
                const color now = data->value[x + y * zox_tst_mp_side], before = zox_tst_map_pan_before[x + 2 + y * zox_tst_mp_side];
                mismatched += now.r != before.r || now.g != before.g;
            }
        }
        zox_tst_check(!mismatched, "[%i] texels aren't the land 2 over from before", mismatched);
        zox_setv(view, ListZoom, 0.5f);
        zox_tst_map_pan_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the zoomed out map redrawn";
    return zox_has(view, MapDrawnBlocks) && zox_getv(view, MapDrawnBlocks) == 2;
}

void zox_tst_map_pan_check(ecs* world) {
    zox_tst_check(zox_getv(zox_tst_mp_view, MapDrawnBlocks) == 2, "zoomed out it's [%i] blocks a texel, not 2",
        zox_getv(zox_tst_mp_view, MapDrawnBlocks));
}
