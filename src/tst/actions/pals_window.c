// tst: pals_window, the pals window of a player with none, then of eight, slimes and people
//  - none: it says so; eight: an icon each, how many
//  - its cells keep their places as one moves in the grid's order (hovered, it does)
//  - widened, its columns follow
//  - an icon clicked leaves the window for the mouse; in the bar it isn't in the window, taken off it can be put in any slot,
//    and stays there
//  - out, blocks march round its icon in the bar as a skill's that's on; resting, it's overlaid in part; stored or the slot
//    empty, neither
//  - the viewer, by the window's button, shows the one put in its slot: its name, level, health and model; there it's not in
//    the window; shut, it's back in its own slot. Its button's lit while it's open
//  - each that's out has a panel under the player's stats; one that's out, taken off the bar and put down, comes back in
//  - left behind with no room by its player (walled in), it's in its ball, and none can be called out there
//  - the key calls as many out as can be, and all in; shut, nothing of it's left
//  - saves pals_window_none, _slime, _person, _out, _wide, _alone .bmp
//  - run: bash bsh/tst.sh pals_window [--window 1280x720] (its two windows side by side)
#define zox_tst_pu_count 8
entity zox_tst_pu_window = 0, zox_tst_pu_viewer = 0, zox_tst_pu_pals[zox_tst_pu_count];
int zox_tst_pu_stage = 0, zox_tst_pu_frames = 0;
double zox_tst_pu_time = 0;
byte zox_tst_pu_shots = 0;
double zox_tst_pu_taken = 0, zox_tst_pu_walled = 0;
byte zox_tst_pu_far = 0;

static void zox_tst_pu_next(void) {
    zox_tst_pu_stage++;
    zox_tst_pu_frames = 0;
    zox_tst_pu_time = zox_current_time;
}

static byte zox_tst_pu_shoot(byte bit, const char* name) {
    if (!((zox_tst_pu_shots >> bit) & 1) && !zox_screenshot_request[0]) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
        zox_tst_pu_shots |= 1u << bit;
        return 0;
    }
    return ((zox_tst_pu_shots >> bit) & 1) && !zox_screenshot_request[0];
}

// a part of either window, the nth with its tag, and what it says
static entity zox_tst_pu_part(ecs* world, entity tag, uint n) {
    entity_array_d* parts = create_entity_array_d(initial_dynamic_array_size);
    pals_tree_collect(world, zox_tst_pu_window, parts);
    pals_tree_collect(world, zox_tst_pu_viewer, parts);
    entity found = 0;
    for (size_t i = 0; i < parts->size && !found; i++) {
        if (zox_has_id(parts->data[i], tag) && !n--) {
            found = parts->data[i];
        }
    }
    dispose_entity_array_d(parts);
    return found;
}

// the window's icon of the box's nth slot
static entity zox_tst_pu_cell(ecs* world, uint n) {
    iter it = zox_children(world, get_window_grid(world, zox_tst_pu_window));
    entity cell = 0;
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            cell = zox_getv(it.entities[i], ChildIndex) == n ? it.entities[i] : cell;
        }
    }
    return cell ? zox_get_child_by_id(world, cell, zox_id(Icon)) : 0;
}

static void zox_tst_pu_says(ecs* world, entity tag, uint n, const char* words) {
    const entity e = zox_tst_pu_part(world, tag, n);
    char* text = zox_valid(e) ? convert_zext_to_text(zox_get(e, TextData)->value, zox_get(e, TextData)->length) : NULL;
    zox_tst_check(text && strstr(text, words), "the window's [%s] [%i] says [%s], not [%s]", zox_get_name(tag), (int) n, text ? text : "nothing", words);
    free(text);
}

// the panels of those out, under the player's stats
static uint zox_tst_pu_panels(ecs* world, entity player) {
    entity panels[zox_children_capacity];
    return zox_get_children_by_id(world, zox_get_link(world, player, CanvasLink), panels, zox_children_capacity, zox_id(PalPartyPanel));
}

// how much of an icon's overlaid, 0 none, 2 it's on
static float zox_tst_pu_overlaid(ecs* world, entity icon) {
    if (zox_valid(icon) && zox_has(icon, IconOn) && zox_valid(zox_get_child_by_id(world, icon, zox_id(IconShine)))) {
        return 2;
    }
    const entity overlay = zox_valid(icon) ? zox_get_child_by_id(world, icon, zox_id(IconOverlay)) : 0;
    if (!zox_valid(overlay) || !zox_getv(overlay, Alpha) || zox_has(overlay, Invisible)) {
        return 0;
    }
    return zox_has(overlay, LocalScale2) ? zox_getv(overlay, LocalScale2).x : zox_getv(overlay, LocalScale1);
}

static float zox_tst_pu_bar_overlaid(ecs* world, entity slot) {
    float most = 0;
    zox_each_linked(world, SlotLink, slot, icon) {
        most = zox_has(icon, Icon) ? float_max(most, zox_tst_pu_overlaid(world, icon)) : most;
    }
    return most;
}

// the keyboard on (off in a hidden window), then F pressed as its reader runs and let go (controllers/tst/input_bindings.c)
static void zox_tst_pu_keyboard(ecs* world, byte press) {
    entity devices[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, zox_players[0], devices, zox_children_capacity, zox_id(Device));
    for (uint i = 0; i < count; i++) {
        if (!zox_has(devices[i], Keyboard)) {
            continue;
        }
        zox_remove(devices[i], Disabled);
        const entity key = keyboard_get_key(world, devices[i], zox_key_f);
        if (press && zox_valid(key)) {
            zox_setm(key, ZeviceButton, process_input_button(0, 1));
            zox_run(world, zox_id(input_actions_system));
            zox_run(world, zox_id(pals_call_system));
            zox_setm(key, ZeviceButton, 0);
        }
    }
}

byte zox_tst_pals_window_ready(ecs* world) {
    if (!zox_tst_pu_stage && !zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_pu_stage * 10000 + zox_tst_pu_frames++);
    const entity player = zox_players[0], character = zox_tst_player_character(world);
    const double t = zox_current_time - zox_tst_pu_time;
    entity* pals = zox_tst_pu_pals;
    if (zox_tst_pu_stage && t > 30) {
        zox_tst_check(0, "stuck at stage [%i], waiting for [%s]", zox_tst_pu_stage, zox_tst_waiting);
        return 1;
    }
    switch (zox_tst_pu_stage) {
        case 0:
            zox_tst_pj_floor(world, character);
            zox_setv(zox_get_link(world, character, RealmLink), ClockTime, (0.5 - sun_day_start) * sun_day_length);
            zox_tst_pu_window = spawn_player_menu_pals(world, player);
            zox_tst_pu_next();
            return 0;
        case 1:
            zox_tst_waiting = "the empty window";
            zox_tst_pj_place(world, character, 0.5f, 0.5f);
            if (t < 1.5 || !zox_tst_pu_shoot(4, "pals_window_alone.bmp")) {
                return 0;
            }
            if (!zox_tst_pu_viewer) {
                pals_viewer_click(world, (ClickEventData) { player, zox_tst_pu_part(world, zox_id(PalViewerButton), 0) });
                zox_tst_pu_viewer = zox_get_child_by_id(world, zox_get_link(world, player, CanvasLink), zox_id(MenuPalViewer));
            }
            if (t < 3.5 || !zox_tst_pu_shoot(0, "pals_window_none.bmp")) {
                return 0;
            }
            zox_tst_check(zox_valid(zox_tst_pu_viewer), "the button opens no viewer");
            zox_tst_pu_says(world, zox_id(PalNameText), 0, "No pals yet");
            zox_tst_pu_says(world, zox_id(PalsCountText), 0, "0 pals");
            // every other one a person of bones, the rest slimes
            entity person = 0;
            const entity realm = zox_get_link(world, character, RealmLink);
            zox_each_link(world, realm, CharacterLinks, kind) {
                if (!person && !zox_has(kind, CharacterSlime) && zox_has(kind, Villager)) {
                    person = kind;
                }
            }
            zox_tst_check(person, "the realm has no villager");
            for (int i = 0; i < zox_tst_pu_count; i++) {
                const float scale = zox_getv(local_terrain, BlockScale);
                const int3 f = zox_tst_pj_feet;
                pals[i] = i & 1 && person ? spawn_character3_npc(world, person, realm, local_terrain, 50 + i, 0, 0,
                    (float3) { (f.x + i) * scale, (f.y + 1.2f) * scale, (f.z + 5) * scale }, quaternion_identity, NULL) :
                    zox_tst_pj_slime(world, realm, 50 + i, i, 5);
                zox_link(world, pals[i], AllyLink, character);
            }
            zox_tst_pu_next();
            return 0;
        case 2:
            zox_tst_waiting = "eight pals";
            zox_tst_pj_place(world, character, 0.5f, 0.5f);
            if (t < 3) {
                return 0;
            }
            for (int i = 0; i < zox_tst_pu_count; i++) {
                zox_tst_check(pal_own(world, player, pals[i]), "[%i] can't be owned", i);
                zox_remove(pals[i], PalJournalBind);
                pal_hold(world, pals[i]);
                zox_remove(pals[i], PalCaptive);
                pal_put_away(world, pals[i]);
            }
            zox_tst_pu_next();
            return 0;
        case 3: {
            zox_tst_waiting = "the first shown";
            for (int i = 0; i < zox_tst_pu_count; i++) {
                if (!zox_is_linked_any(world, pals[i], TextureLink)) {
                    zox_tst_waiting = "a pal's picture";
                    return 0;
                }
            }
            if (t < 2 || !zox_tst_pu_shoot(1, "pals_window_slime.bmp")) {
                return 0;
            }
            zox_tst_pu_says(world, zox_id(PalNameText), 0, "No pal here");
            zox_tst_pu_says(world, zox_id(PalsCountText), 0, "8 pals\n0/2 out");
            for (int i = 0; i < zox_tst_pu_count; i++) {
                const entity icon = zox_tst_pu_cell(world, i);
                zox_tst_check(zox_valid(icon) && zox_get_link(world, icon, DataLink) == pals[i], "[%i]'s icon isn't its own", i);
            }
            zox_tst_check(!zox_valid(zox_get_link(world, zox_tst_pu_cell(world, zox_tst_pu_count), DataLink)), "there's a ninth");
            const entity moved = zox_get_parent(world, zox_tst_pu_cell(world, 1));
            zox_add(moved, Coward);     // any tag, another table
            zox_add(zox_get_parent(world, moved), Refresh);
            zox_tst_check(!zox_valid(zox_get_link(world, zox_tst_pu_viewer, PalPortrayed)), "its slot empty, the viewer shows one");
            pal_box_click(world, (ClickEventData) { player, zox_tst_pu_cell(world, 1) });
            pals_icon_click(world, (ClickEventData) { player, zox_tst_pu_part(world, zox_id(PalViewSlot), 0) });
            zox_tst_pu_next();
            return 0;
        }
        case 4:
            zox_tst_waiting = "the second shown";
            if (t < 2 || !zox_tst_pu_shoot(2, "pals_window_person.bmp")) {
                return 0;
            }
            const int2 first = zox_getv(zox_get_parent(world, zox_tst_pu_cell(world, 0)), LayoutPosition);
            const int2 step = int2_sub(zox_getv(zox_get_parent(world, zox_tst_pu_cell(world, 5)), LayoutPosition), first);
            int astray = 0;
            for (int i = 0; i < 24; i++) {
                const int2 at = zox_getv(zox_get_parent(world, zox_tst_pu_cell(world, i)), LayoutPosition);
                astray += at.x != first.x + step.x * (i % 4) || at.y != first.y + step.y * (i / 4);
            }
            zox_tst_check(step.x > 0 && step.y < 0 && !astray, "[%i] cells are out of their places, a step [%ix%i]", astray, step.x, step.y);
            char name[64], cut[16];
            snprintf(cut, sizeof(cut), "%.12s", pal_name(world, pals[1], name, sizeof(name)));
            zox_tst_pu_says(world, zox_id(PalNameText), 0, cut);
            const entity view = zox_tst_pu_part(world, zox_id(PalViewSlot), 0);
            zox_tst_check(zox_getv(zox_tst_pu_part(world, zox_id(PalViewerFrame), 0), ActiveState), "the viewer open, its button isn't lit");
            zox_tst_check(zox_get_link(world, view, DataLink) == pals[1], "the second isn't in the viewer's slot");
            zox_tst_check(!zox_valid(zox_get_link(world, zox_tst_pu_cell(world, 1), DataLink)), "in the viewer, it's in the window too");
            zox_tst_check(zox_get_link(world, zox_tst_pu_viewer, PalPortrayed) == pals[1], "its portrait isn't the second's");
            pals_icon_click(world, (ClickEventData) { player, view });      // out of it again
            const entity mouse = get_player_data_mouse(world, player);
            zox_tst_check(zox_get_link(world, mouse, DataLink) == pals[1], "the second isn't on the mouse");
            zox_tst_check(data_ui_transfer(world, mouse, pal_bar_slot(world, character, 4)), "it can't be put in the bar");
            zox_tst_check(!zox_tst_pu_bar_overlaid(world, pal_bar_slot(world, character, 4)), "stored, it's overlaid");
            const char* why = pal_summon(world, player, pals[1]);
            zox_tst_check(!why, "it doesn't come out: %s", why);
            zox_tst_pu_next();
            return 0;
        case 5:
            zox_tst_waiting = "it out, in the bar";
            if (t < 2 || !zox_tst_pj_landed(world, pals[1])) {
                return 0;
            }
            zox_tst_pu_says(world, zox_id(PalsCountText), 0, "8 pals\n1/2 out");
            zox_tst_check(pal_slot_of(world, character, pals[1]) == 5, "it's in slot [%i], not [5]", pal_slot_of(world, character, pals[1]));
            for (int i = 0; i < zox_tst_pu_count; i++) {
                zox_tst_check(zox_get_link(world, zox_tst_pu_cell(world, i), DataLink) != pals[1], "in the bar, it's in the window too");
            }
            zox_tst_check(zox_tst_pu_bar_overlaid(world, pal_bar_slot(world, character, 4)) > 1, "out, its icon's overlaid [%.2f]", zox_tst_pu_bar_overlaid(world, pal_bar_slot(world, character, 4)));
            zox_tst_check(!zox_tst_pu_bar_overlaid(world, pal_bar_slot(world, character, 5)), "an empty slot's overlaid");
            if (!zox_tst_pu_shoot(3, "pals_window_out.bmp")) {
                return 0;
            }
            // widened two cells and a bit
            const int2 size = zox_getv(zox_tst_pu_window, LayoutSize), cell = zox_getv(zox_get_parent(world, zox_tst_pu_cell(world, 0)), LayoutSize);
            zox_setv(zox_tst_pu_window, LayoutSize, ((int2) { size.x + cell.x * 5 / 2, size.y }));
            zox_add(zox_tst_pu_window, Dirty);
            const entity other = pal_bar_slot(world, character, 6);
            zox_set_link(world, other, DataLink, pals[1]);
            zox_add(other, DataDirty);
            pal_dismiss(world, pals[1]);
            zox_tst_pu_next();
            return 0;
        case 6:
            zox_tst_waiting = "it called in, then two by the key";
            if (t < 2 || !zox_is_disabled(pals[1]) || !zox_tst_pu_shoot(5, "pals_window_wide.bmp")) {
                return 0;
            }
            const byte2 cells = zox_getv(get_window_grid(world, zox_tst_pu_window), GridSize);
            zox_tst_check(cells.x == 6 && cells.y == 4, "widened its grid is [%ix%i], not [6x4]", cells.x, cells.y);
            zox_tst_check(pal_slot_of(world, character, pals[1]) == 7, "it's in slot [%i], not only [7]", pal_slot_of(world, character, pals[1]));
            zox_tst_check(!zox_tst_pu_bar_overlaid(world, pal_bar_slot(world, character, 4)), "its old slot's still overlaid");
            zox_tst_check(!zox_tst_pu_bar_overlaid(world, pal_bar_slot(world, character, 6)), "called in, it's overlaid");
            const entity taker = get_player_data_mouse(world, player);
            zox_tst_check(data_ui_transfer(world, pal_bar_slot(world, character, 6), taker), "it can't be taken off the bar");
            pal_box_click(world, (ClickEventData) { player, zox_tst_pu_cell(world, zox_tst_pu_count + 2) });
            data_ui_set(world, zox_tst_pu_part(world, zox_id(PalViewSlot), 0), pals[0]);
            zox_tst_pu_keyboard(world, 0);
            zox_tst_pu_next();
            return 0;
        case 7:
            zox_tst_waiting = "two called out by the key";
            if (zox_tst_pu_frames == 30) {
                zox_tst_check(!pal_slot_of(world, character, pals[1]) && zox_get_link(world, zox_tst_pu_cell(world, zox_tst_pu_count + 2), DataLink) == pals[1], "put in the eleventh slot, it isn't there");
                zox_tst_check(!zox_valid(zox_get_link(world, get_player_data_mouse(world, player), DataLink)), "put back, it's on the mouse");
            }
            if (zox_tst_pu_frames == 31) {
                zox_tst_pu_keyboard(world, 1);
            }
            if (zox_tst_pu_frames < 32 || !zox_tst_pj_landed(world, pals[0]) || !zox_tst_pj_landed(world, pals[1])) {
                return 0;
            }
            zox_tst_check(pals_out(world, player) == 2, "[%i] are out, not 2", (int) pals_out(world, player));
            // out, overlaid in the viewer too; shut, it's back in the window
            zox_tst_check(zox_tst_pu_overlaid(world, zox_tst_pu_part(world, zox_id(PalViewSlot), 0)) > 1, "out, it isn't overlaid in the viewer");
            zox_delete(zox_tst_pu_viewer);
            zox_tst_pu_viewer = 0;
            zox_tst_check(zox_tst_pu_panels(world, player) == 2, "[%u] panels for the two out", zox_tst_pu_panels(world, player));
            pal_dismiss(world, pals[0]);
            data_ui_set(world, pal_bar_slot(world, character, 6), pals[1]);
            zox_tst_pu_next();
            return 0;
        case 8: {
            zox_tst_waiting = "the one taken off the bar to come back in";
            const entity held = get_player_data_mouse(world, player), from = pal_bar_slot(world, character, 6);
            if (!zox_tst_pu_taken && zox_has(pals[1], PalSlot) && zox_getv(pals[1], PalSlot) == 7) {
                zox_tst_check(data_ui_transfer(world, from, held), "out, it can't be taken off the bar");
                zox_tst_pu_taken = zox_current_time;
            }
            if (!zox_tst_pu_taken || zox_current_time - zox_tst_pu_taken < 1.5) {
                return 0;
            }
            if (zox_valid(zox_get_link(world, held, DataLink))) {
                zox_tst_check(zox_has(pals[1], PalSummoned), "on the mouse still, it's called in");
                data_ui_set(world, held, 0);        // put down
                return 0;
            }
            if (!zox_is_disabled(pals[1])) {
                return 0;
            }
            zox_tst_check(!zox_tst_pu_panels(world, player), "[%u] panels, none's out", zox_tst_pu_panels(world, player));
            zox_tst_check(!pal_summon(world, player, pals[1]), "it doesn't come out again");
            zox_tst_pu_next();
            return 0;
        }
        case 9: {
            zox_tst_waiting = "one left behind to go in, its player walled in";
            zox_tst_pj_place(world, character, 0.5f, 0.5f);
            if (!zox_tst_pu_walled && zox_tst_pj_landed(world, pals[1])) {
                const int3 f = zox_tst_pj_feet;
                const int r = zox_getv(local_terrain, BlockScale) < 0.75f ? 2 : 1;
                for (int x = -r; x <= r; x++) for (int z = -r; z <= r; z++) for (int y = 0; y < 6; y++) {
                    if (abs(x) == r || abs(z) == r) {
                        terrain_queue_voxel(world, local_terrain, (int3) { f.x + x, f.y + y, f.z + z }, zox_tst_pj_block(world, character), 0);
                    }
                }
                zox_tst_pu_walled = zox_current_time;
            }
            if (!zox_tst_pu_walled || zox_current_time - zox_tst_pu_walled < 1.5) {
                return 0;
            }
            if (!zox_tst_pu_far) {
                zox_tst_pu_far = 1;
                zox_tst_check(zox_has(pals[1], PalSummoned), "it went in before it was left");
                zox_tst_pj_place(world, pals[1], pal_lost_distance * 3, 0.5f);
                return 0;
            }
            if (!zox_is_disabled(pals[1])) {
                return 0;
            }
            zox_tst_check(pal_summon(world, player, pals[1]), "walled in, one comes out");
            zox_setv(pals[3], PalRestUntil, zox_current_time + pal_faint_rest / 2);
            zox_tst_pu_next();
            return 0;
        }
        case 10:
            if (zox_tst_pu_frames < 60) {
                zox_setv(pals[3], PalRestUntil, zox_current_time + pal_faint_rest / 2);     // halfway however long the frames are
                return 0;
            }
            if (zox_tst_pu_frames == 60) {
                zox_tst_check(zox_get_link(world, zox_tst_pu_cell(world, 0), DataLink) == pals[0], "the viewer shut, its pal isn't back in the window");
                zox_tst_check(!zox_getv(zox_tst_pu_part(world, zox_id(PalViewerFrame), 0), ActiveState), "the viewer shut, its button's lit still");
                const float resting = zox_tst_pu_overlaid(world, zox_tst_pu_cell(world, 3));
                zox_tst_check(resting > 0.3f && resting < 0.7f, "resting, its icon's overlaid [%.2f]", resting);
                zox_delete(zox_tst_pu_window);
            }
            if (zox_tst_pu_frames < 65) {
                return 0;
            }
            zox_tst_check(!zox_valid(zox_tst_pu_window), "the window's still there");
            zox_tst_pu_next();
            return 0;
    }
    return 1;
}

void zox_tst_pals_window_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pu_stage == 11, "it stopped at stage [%i]", zox_tst_pu_stage);
}
