// tst: stress_texture_graphs, 200 frames regenerated every frame for 40 frames (a new colour each time), every 4th
//  deleted mid storm, then left to settle
//  - each drawn by its graph's stack, queued (NodeGraphQueued) till the frame has time: the last colour drawn last
//  - after: none Generating, every left one its last colour at its centre (a 33 high frame's gradient is 1 there)
//  - no processes made for them (NodeProcessLink)
//  - run: bash bsh/tst.sh stress_texture_graphs
#define zox_tst_stg_count 200
#define zox_tst_stg_storm 40
static entity zox_tst_stg_textures[zox_tst_stg_count];
static int zox_tst_stg_frames;
static int zox_tst_stg_processes;  // frames one of them had a process
static int zox_tst_stg_settled;   // the frame they settled, checked and deleted
static int zox_tst_stg_wrong = -1, zox_tst_stg_alive, zox_tst_stg_busy;

static color zox_tst_stg_color(int i, int frame) {
    return (color) { (i * 7 + frame * 13) % 200 + 20, (i * 3 + frame * 5) % 200 + 20, 90, 255 };
}

byte zox_tst_stress_texture_graphs_ready(ecs* world) {
    const int frame = zox_tst_stg_frames++;
    if (!frame) {
        for (int i = 0; i < zox_tst_stg_count; i++) {
            const entity e = spawn_texture(world, prefab_texture, (int2) { 48, 33 });
            zox_setv(e, OutlineColor, color_black);
            zox_setv(e, OutlineThickness, 2);
            zox_setv(e, FrameCorner, 3);
            zox_setv(e, FillColor, zox_tst_stg_color(i, 0));
            set_texture_graph(world, e, texture_graph_frame);
            zox_tst_stg_textures[i] = e;
        }
        return 0;
    }
    for (int i = 0; i < zox_tst_stg_count; i++) {
        const entity e = zox_tst_stg_textures[i];
        zox_tst_stg_processes += zox_valid(e) && zox_valid(zox_get_link(world, e, NodeProcessLink));
    }
    if (frame <= zox_tst_stg_storm) {
        for (int i = 0; i < zox_tst_stg_count; i++) {
            const entity e = zox_tst_stg_textures[i];
            if (!zox_valid(e)) {
                continue;
            }
            if (frame == zox_tst_stg_storm / 2 && i % 4 == 0) {
                zox_delete(e);
                continue;
            }
            zox_setv(e, FillColor, zox_tst_stg_color(i, frame));
            zox_setv(e, Generate, zox_dirty_trigger);
        }
        return 0;
    }
    if (zox_tst_stg_settled) {
        return 1;
    }
    zox_tst_waiting = "the storm's graphs to settle";
    for (int i = 0; i < zox_tst_stg_count; i++) {
        const entity e = zox_tst_stg_textures[i];
        if (zox_valid(e) && texture_generating(world, e)) {
            return 0;
        }
    }
    zox_tst_stg_settled = frame;
    zox_tst_stg_wrong = zox_tst_stg_alive = 0;
    for (int i = 0; i < zox_tst_stg_count; i++) {
        const entity e = zox_tst_stg_textures[i];
        if (!zox_valid(e)) {
            continue;
        }
        zox_tst_stg_alive++;
        const TextureData* data = zox_get(e, TextureData);
        const color last = zox_tst_stg_color(i, zox_tst_stg_storm);
        zox_tst_stg_wrong += data->length != 48 * 33 || !color_equal(data->value[16 * 48 + 24], last);
        zox_tst_stg_busy += zox_has(e, Generating);
        zox_delete(e);
    }
    zox_tst_check(!zox_tst_stg_busy, "[%i] still Generating", zox_tst_stg_busy);
    return 0;
}

void zox_tst_stress_texture_graphs_check(ecs* world) {
    zox_log("[tst] [metric] stress_texture_graphs settled in [%i] frames", zox_tst_stg_frames);
    zox_tst_check(zox_tst_stg_alive == zox_tst_stg_count * 3 / 4, "[%i] textures left, not 3 in 4", zox_tst_stg_alive);
    zox_tst_check(!zox_tst_stg_wrong, "[%i] textures aren't their last colour", zox_tst_stg_wrong);
    zox_tst_check(!zox_tst_stg_processes, "processes made for a stacked graph's textures, [%i] frames", zox_tst_stg_processes);
}
