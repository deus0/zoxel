// tst: tooltip_gone, a tooltip clears when the element it shows for goes (deleted, i.e. its window closed under the
//  mouse, or popping out): tooltips stuck in game
//  - links the canvas' tooltip to a stand in element with text, as hovering does, then deletes the element
//  - the tooltip then clears its text (waited on, capped at 60 frames)
//  - on the menus (no game, no player character)
//  - run: bash bsh/tst.sh tooltip_gone
byte zox_tst_tg_stage = 0;
int zox_tst_tg_frames = 0;
int zox_tst_tg_shown = 0, zox_tst_tg_left = -1;

byte zox_tst_tooltip_gone_ready(ecs* world) {
    // on the menus, no game: the player's canvas has its tooltip from the start
    zox_tst_tg_frames++;
    zox_tst_waiting = "the player's canvas and its tooltip";
    const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
    const entity tooltip = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(Tooltip)) : 0;
    if (!zox_valid(tooltip)) {
        if (zox_tst_tg_frames > 600) {
            zox_tst_check(0, "the canvas has no tooltip");
            return 1;
        }
        return 0;
    }
    zox_tst_progress(zox_tst_tg_frames);
    zox_tst_waiting = "the tooltip to clear";
    static entity element = 0;
    if (zox_tst_tg_stage == 0) {
        // hovering it: linked, its text shown
        element = zox_new();
        zox_link(world, tooltip, TooltipLink, element);
        set_entity_text(world, tooltip, "a stuck tooltip");
        zox_tst_tg_stage = 1;
        zox_tst_tg_frames = 0;
        return 0;
    }
    if (zox_tst_tg_stage == 1) {
        // its text shown, or a 60 frame cap for the check to say it didn't
        zox_tst_tg_shown = zox_get(tooltip, TextData)->length;
        if (!zox_tst_tg_shown && zox_tst_tg_frames < 60) {
            return 0;
        }
        zox_delete(element);
        zox_tst_tg_stage = 2;
        zox_tst_tg_frames = 0;
        return 0;
    }
    // cleared, or a 60 frame cap for the check to say it kept its text
    zox_tst_tg_left = zox_get(tooltip, TextData)->length;
    return !zox_tst_tg_left || zox_tst_tg_frames >= 60;
}

void zox_tst_tooltip_gone_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_tg_shown > 0, "the tooltip didn't show its text while linked");
    zox_tst_check(zox_tst_tg_left == 0, "the tooltip kept [%i] characters after its element was deleted", zox_tst_tg_left);
}

void zox_tsts_tooltip_gone(ecs* world) {
    zox_tst_add("tooltip_gone", zox_tst_tooltip_gone_ready, zox_tst_tooltip_gone_check, 60);
    zox_tst_set_setup("tooltip_gone", zox_tst_ui_setup_or(NULL), 1);
}
