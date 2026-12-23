// terminal_wheel: the mouse wheel scrolls the in-game terminal history, up is older lines like the up key
//  - the wheel scrolls the history back, new output keeps the reader's place while scrolled back
//  - run: bash bsh/tst.sh terminal_wheel
static byte zox_tst_terminal_wheel_ready(ecs* world) {
    static int step;
    static int frames;
    static entity panel;
    if (step == 0) {
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        zox_setv(dbg_player, PlayerState, zox_player_state_playing);
        panel = spawn_menu_terminal(world, canvas);
        if (!panel) {
            return 0;
        }
        step++;
        return 0;
    }
    if (step == 1) {
        for (int i = 0; i < 40; i++) {
            terminal_output(world, panel, "line");
        }
        zox_tst_check(zox_getv(panel, TerminalScroll) == 0, "history starts scrolled to [%i]", zox_getv(panel, TerminalScroll));
        zox_tst_mouse(int2_zero, 0);
        zox_tst_mouse_wheel(1);
        step++;
        return 0;
    }
    if (step == 2) {
        zox_tst_mouse_wheel(0);
        step++;
        return 0;
    }
    zox_tst_waiting = "the wheel to scroll the history";
    frames++;
    if (zox_getv(panel, TerminalScroll) <= 0 && frames < 60) {
        return 0;
    }
    zox_tst_check(zox_getv(panel, TerminalScroll) == 1, "one wheel notch up: scroll is [%i], expected 1", zox_getv(panel, TerminalScroll));
    terminal_output(world, panel, "line");
    zox_tst_check(zox_getv(panel, TerminalScroll) == 2, "new output while scrolled back: scroll is [%i], expected 2", zox_getv(panel, TerminalScroll));
    zox_tst_mouse_end();
    return 1;
}
