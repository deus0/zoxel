// tst: texture_stack_budget, 300 frames queued at once are drawn across frames (texture_stack_budget a frame), all of
//  them in the end
//  - no frame draws them all (the budget holds), every frame till they're done draws some (none starved)
//  - recoloured by a timed event (zoxp_spawn, as a restyle) while some wait and some draw: all end the new colour
//  - run: bash bsh/tst.sh texture_stack_budget
#define zox_tst_tsb_count 300
static const int2 zox_tst_tsb_size = { 192, 64 };     // big enough that no machine draws them all in a frame
static entity zox_tst_tsb_textures[zox_tst_tsb_count];
static int zox_tst_tsb_frames, zox_tst_tsb_most, zox_tst_tsb_stalls, zox_tst_tsb_queued = -1;
static byte zox_tst_tsb_recolored;

static int zox_tst_tsb_left(ecs* world) {
    int left = 0;
    for (int i = 0; i < zox_tst_tsb_count; i++) {
        left += zox_has(zox_tst_tsb_textures[i], Generate);
    }
    return left;
}

static const color zox_tst_tsb_outline = { 255, 0, 0, 255 };

static void zox_tst_tsb_recolor(ecs* world, entity e) {
    zox_tst_tsb_recolored = 1;
    for (int i = 0; i < zox_tst_tsb_count; i++) {
        zox_setv(zox_tst_tsb_textures[i], OutlineColor, zox_tst_tsb_outline);
        texture_generate(world, zox_tst_tsb_textures[i]);
    }
}

byte zox_tst_texture_stack_budget_ready(ecs* world) {
    if (!zox_tst_tsb_frames++) {
        for (int i = 0; i < zox_tst_tsb_count; i++) {
            const entity e = spawn_texture(world, prefab_texture, zox_tst_tsb_size);
            zox_setv(e, OutlineThickness, 2);
            zox_setv(e, FrameCorner, 3);
            set_texture_graph(world, e, texture_graph_frame);
            zox_tst_tsb_textures[i] = e;
        }
        return 0;
    }
    const int left = zox_tst_tsb_left(world);
    if (zox_tst_tsb_frames == 3) {
        delay_event(world, &zox_tst_tsb_recolor, zox_tst_tsb_textures[0], 0);
    }
    if (zox_tst_tsb_queued >= 0 && zox_tst_tsb_frames != 4) {    // the drawn ones queued again that frame
        const int drawn = zox_tst_tsb_queued - left;
        zox_tst_tsb_most = int_max(zox_tst_tsb_most, drawn);
        zox_tst_tsb_stalls += zox_tst_tsb_queued && !drawn;
    }
    if (left || zox_tst_tsb_queued < 0 || !zox_tst_tsb_recolored) {   // a fast machine is done before the recolour
        zox_tst_tsb_queued = left || zox_tst_tsb_queued >= 0 ? left : -1;
        zox_tst_waiting = "the queued frames drawn";
        return 0;
    }
    return 1;
}

void zox_tst_texture_stack_budget_check(ecs* world) {
    zox_log("[tst] [metric] texture_stack_budget: [%i] frames, [%i] at most in one", zox_tst_tsb_frames, zox_tst_tsb_most);
    zox_tst_check(zox_tst_tsb_most > 0 && zox_tst_tsb_most < zox_tst_tsb_count, "[%i] drawn in one frame", zox_tst_tsb_most);
    zox_tst_check(!zox_tst_tsb_stalls, "[%i] frames drew none while some waited", zox_tst_tsb_stalls);
    int stale = 0;
    for (int i = 0; i < zox_tst_tsb_count; i++) {
        const TextureData* data = zox_get(zox_tst_tsb_textures[i], TextureData);
        stale += data->length != zox_tst_tsb_size.x * zox_tst_tsb_size.y || !color_equal(data->value[zox_tst_tsb_size.x / 2], zox_tst_tsb_outline);    // an edge's middle
        zox_delete(zox_tst_tsb_textures[i]);
    }
    zox_tst_check(!stale, "[%i] not in their newest colour", stale);
}
