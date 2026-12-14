// tst: window_respawn, a window deleted and respawned in one deferred block (a menu refreshed: close, then open)
//  - the replacement is the canvas' child and found by its tag, the holder's link (as a player's to its menu) is it
//  - the old one is gone, a holder linked to it alone has no link left (not one to whatever reuses its id)
//  - again with the delete merged first, so the respawn takes its freed id: the stale link must not follow it
//  - again respawned and relinked first, the old one deleted after (a close after the open), in one deferred block
//  - again with the old one deleted a frame after (a pop out)
//  - popped out and respawned in one deferred block: a toggle by its tag (the taskbar's) finds the open one, not the
//      one popping out, so it closes it rather than opening a third
static entity zox_tst_wr_canvas, zox_tst_wr_windows[6], zox_tst_wr_holder, zox_tst_wr_stale[4];

static entity zox_tst_wr_spawn(ecs* world) {
    return spawn_window(world, prefab_window, prefab_body, "Respawn", zox_tst_wr_canvas, int2_zero, (int2) { 160, 100 },
        float2_half, 6, byte2_single(3), &button_event_close_window).x;
}

// the holder relinks to the new window, the stale one keeps its link to the old
static entity zox_tst_wr_link_new(ecs* world, entity old, entity stale) {
    zox_set_link(world, stale, ElementLink, old);
    zox_delete(old);
    const entity e = zox_tst_wr_spawn(world);
    zox_set_link(world, zox_tst_wr_holder, ElementLink, e);
    return e;
}

static void zox_tst_wr_check_links(ecs* world, byte index) {
    const entity old = zox_tst_wr_windows[index], e = zox_tst_wr_windows[index + 1];
    entity found[8];
    const uint count = zox_get_children_by_id(world, zox_tst_wr_canvas, found, 8, zox_id(Window));
    byte has_new = 0;
    for (uint i = 0; i < count; i++) {
        has_new |= found[i] == e;
    }
    zox_tst_check(!zox_alive(old), "respawn [%i]: the old window [%lu] lives on", index, old);
    zox_tst_check(zox_valid(e) && zox_get_parent(world, e) == zox_tst_wr_canvas, "respawn [%i]: the new window isn't the canvas' child", index);
    zox_tst_check(has_new, "respawn [%i]: the canvas' [%i] windows don't include the new one", index, count);
    zox_tst_check(zox_get_link(world, zox_tst_wr_holder, ElementLink) == e, "respawn [%i]: the holder links to [%lu], not the new window [%lu]",
        index, zox_get_link(world, zox_tst_wr_holder, ElementLink), e);
    const entity stale = zox_get_link(world, zox_tst_wr_stale[index], ElementLink);
    zox_tst_check(!stale, "respawn [%i]: a link to the old window [%lu] still reads [%lu] (new [%lu])", index, old, stale, e);
    zox_log("[tst] respawn [%i]: old [%lu] index [%u], new [%lu] index [%u]", index, old, (uint) old, e, (uint) e);
}

static entity zox_tst_wr_spawn_ui(ecs* world, entity player) {
    (void) player;
    return zox_tst_wr_spawn(world);
}

// the new window opened and linked first, the old one closed after
static entity zox_tst_wr_open_first(ecs* world, entity old, entity stale) {
    zox_set_link(world, stale, ElementLink, old);
    const entity e = zox_tst_wr_spawn(world);
    zox_set_link(world, zox_tst_wr_holder, ElementLink, e);
    return e;
}

static byte zox_tst_window_respawn_ready(ecs* world) {
    static int stage;
    zox_tst_progress(stage);
    if (!zox_tst_wr_canvas) {
        zox_tst_wr_canvas = zox_tst_ui_fixture_canvas(world);
        return 0;
    }
    if (stage == 0) {
        zox_tst_wr_holder = zox_new();
        for (int i = 0; i < 4; i++) {
            zox_tst_wr_stale[i] = zox_new();
        }
        zox_tst_wr_windows[0] = zox_tst_wr_spawn(world);
        zox_set_link(world, zox_tst_wr_holder, ElementLink, zox_tst_wr_windows[0]);
    } else if (stage == 1) {
        // the delete and respawn in one deferred block
        zox_defer_begin();
        zox_tst_wr_windows[1] = zox_tst_wr_link_new(world, zox_tst_wr_windows[0], zox_tst_wr_stale[0]);
        zox_defer_end();
    } else if (stage == 2) {
        zox_tst_wr_check_links(world, 0);
        // the delete merged, then the respawn reuses the freed ids
        zox_set_link(world, zox_tst_wr_stale[1], ElementLink, zox_tst_wr_windows[1]);
        zox_defer_begin();
        zox_delete(zox_tst_wr_windows[1]);
        zox_defer_end();
        zox_tst_wr_windows[2] = zox_tst_wr_spawn(world);
        zox_set_link(world, zox_tst_wr_holder, ElementLink, zox_tst_wr_windows[2]);
    } else if (stage == 3) {
        zox_tst_wr_check_links(world, 1);
        zox_defer_begin();
        zox_tst_wr_windows[3] = zox_tst_wr_open_first(world, zox_tst_wr_windows[2], zox_tst_wr_stale[2]);
        zox_delete(zox_tst_wr_windows[2]);
        zox_defer_end();
    } else if (stage == 4) {
        zox_tst_wr_check_links(world, 2);
        zox_tst_wr_windows[4] = zox_tst_wr_open_first(world, zox_tst_wr_windows[3], zox_tst_wr_stale[3]);
    } else if (stage == 5) {
        zox_delete(zox_tst_wr_windows[3]);
    } else if (stage == 6) {
        zox_tst_wr_check_links(world, 3);
        zox_defer_begin();
        ui_pop_out(world, zox_tst_wr_windows[4]);
        zox_tst_wr_windows[5] = zox_tst_wr_spawn(world);
        zox_defer_end();
    } else {
        const entity opened = toggle_ui_with_id(world, zox_tst_wr_spawn_ui, zox_id(Window), dbg_player);
        zox_tst_check(!opened, "a toggle by its tag opened [%lu]: it found the window popping out, not the open one", opened);
        zox_tst_check(zox_has(zox_tst_wr_windows[5], UIClosing), "a toggle by its tag didn't close the open window");
        return 1;
    }
    stage++;
    return 0;
}
