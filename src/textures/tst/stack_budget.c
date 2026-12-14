// tst: texture_stack_budget, 300 frames queued at once are drawn across frames (texture_stack_budget a frame), all of
//  them in the end
//  - no frame draws them all (the budget holds), every frame till they're done draws some (none starved)
//  - run: bash bsh/tst.sh texture_stack_budget
#define zox_tst_tsb_count 300
static entity zox_tst_tsb_textures[zox_tst_tsb_count];
static int zox_tst_tsb_frames, zox_tst_tsb_most, zox_tst_tsb_stalls, zox_tst_tsb_queued = -1;

static int zox_tst_tsb_left(ecs* world) {
    int left = 0;
    for (int i = 0; i < zox_tst_tsb_count; i++) {
        left += zox_has(zox_tst_tsb_textures[i], NodeGraphQueued);
    }
    return left;
}

byte zox_tst_texture_stack_budget_ready(ecs* world) {
    if (!zox_tst_tsb_frames++) {
        for (int i = 0; i < zox_tst_tsb_count; i++) {
            const entity e = spawn_texture(world, prefab_texture, (int2) { 96, 32 });
            zox_setv(e, OutlineThickness, 2);
            zox_setv(e, FrameCorner, 3);
            set_texture_graph(world, e, texture_graph_frame);
            zox_tst_tsb_textures[i] = e;
        }
        return 0;
    }
    const int left = zox_tst_tsb_left(world);
    if (zox_tst_tsb_queued >= 0) {
        const int drawn = zox_tst_tsb_queued - left;
        zox_tst_tsb_most = int_max(zox_tst_tsb_most, drawn);
        zox_tst_tsb_stalls += zox_tst_tsb_queued && !drawn;
    }
    if (left || zox_tst_tsb_queued < 0) {
        zox_tst_tsb_queued = left ? left : zox_tst_tsb_queued;
        zox_tst_waiting = "the queued frames drawn";
        return 0;
    }
    return 1;
}

void zox_tst_texture_stack_budget_check(ecs* world) {
    zox_log("[tst] [metric] texture_stack_budget: [%i] frames, [%i] at most in one", zox_tst_tsb_frames, zox_tst_tsb_most);
    zox_tst_check(zox_tst_tsb_most > 0 && zox_tst_tsb_most < zox_tst_tsb_count, "[%i] drawn in one frame", zox_tst_tsb_most);
    zox_tst_check(!zox_tst_tsb_stalls, "[%i] frames drew none while some waited", zox_tst_tsb_stalls);
    for (int i = 0; i < zox_tst_tsb_count; i++) {
        zox_delete(zox_tst_tsb_textures[i]);
    }
}
