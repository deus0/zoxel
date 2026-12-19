#ifndef zox_module_universe
// tst: body_views, a whole character (body, clothes, hat) in the void from 4 viewports, to look at
//  - bash bsh/tools/body.sh (your settings, i.e. Block Res 5), then look at tst/body_views.png
//      (top left +z, top right +x, bottom left -z, bottom right above at an angle)
//  - zox_tst_body_wear=helm,cuirass,sword bash bsh/tools/body.sh: the realm's items named so worn too (a dev tool)
//  - on the main menu: its own realm (seed zox_tst_seed, else 666), a character of the player's kind (it wears
//      the realm's gear) spawned in the void far from the menu's scene, held still (no ground), 4 viewport cameras
//      round it on gray (spawn_viewport_camera, camera_look_at), the hud and menu view hidden
//  - checks: each view drew the character (its middle isn't all gray), each piece of clothes centred over its part
//  - logs the body's voxels from the front and side, and where its parts and clothes sit (as tst clothes)
//  - here, not in models: it needs the character, parts, equipment and player prefabs, models load before them
//  - model_views is one part on its own (src/models/tst/model_views.c), this is them put together
//  - later: animations, a strip of screenshots a few frames apart (refactors.md)
extern char zox_screenshot_request[256];
extern byte nohud;
#define zox_tst_body_views_count 4
const double zox_tst_body_views_settle = 4.0;   // seconds after spawning, for the body, gear and its mesh
const float3 zox_tst_body_views_spot = { 0, 1000, 0 }; // the void, past the menu's sky
const char* zox_tst_body_views_names[zox_tst_body_views_count] = { "+z", "+x", "-z", "above" };
byte zox_tst_body_views_stage = 0;
int zox_tst_body_views_frames = 0;
double zox_tst_body_views_time = 0;
entity zox_tst_body_views_realm = 0;
entity zox_tst_body_views_character = 0;
entity zox_tst_body_views_cameras[zox_tst_body_views_count];
entity zox_tst_body_views_parts = 0;
entity zox_tst_body_views_scroll_frame = 0;
int2 zox_tst_body_views_scroll_point = { 0 };
float zox_tst_body_views_scroll_start = 0;

static inline void zox_tst_body_views_touch(ecs* world, int2 position, byte down) {
    zox_tst_touch(zox_getv(main_app, WindowSize), position, down);
}

// a dev tool: zox_tst_body_wear=<names> (i.e. helm,cuirass,sword) wears the realm's items named so, once dressed:
//  each in every gear slot of its SlotType (a pair of gauntlets, a sword on the back)
static byte zox_tst_body_views_wear(ecs* world, entity realm, entity character) {
    static byte worn = 0;
    const char* wanted = getenv("zox_tst_body_wear");
    const entity body = zox_get_child_by_id(world, character, zox_id(Body));
    if (worn || !wanted || !wanted[0] || !zox_valid(body)) {
        return 0;
    }
    worn = 1;
    entity_array_d* slots = get_equip_slots_in_children(world, body, zox_id(EquipSlot));
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity item = it.entities[i];
            if (!zox_has(item, Item) || !zox_has(item, SlotType) || !zox_has(item, ZoxName)) {
                continue;
            }
            // its name's last word one of the wanted ("iron helm": helm)
            const char* name = zox_get_name(item);
            const char* word = strrchr(name, ' ') ? strrchr(name, ' ') + 1 : name;
            const size_t length = strcspn(word, "_");
            byte found = 0;
            for (const char* token = wanted; *token && !found; token += strcspn(token, ",") + 1) {
                found = strcspn(token, ",") == length && !strncmp(token, word, length);
                if (!token[strcspn(token, ",")]) {
                    break;
                }
            }
            if (!found) {
                continue;
            }
            for (size_t k = 0; k < slots->size; k++) {
                if (can_place_in_slot(world, slots->data[k], item)) {
                    zox_set_link(world, slots->data[k], DataLink, spawn_user_item(world, character, item));
                    zox_log("[tst] wearing [%s]", name);
                }
            }
        }
    }
    dispose_entity_array_d(slots);
    zox_setv(character, BodyDirty, zox_generate_body_start);
    return 1;
}

byte zox_tst_body_views_ready(ecs* world) {
    zox_tst_body_views_frames++;
    zox_tst_progress(zox_tst_body_views_stage * 10000 + zox_tst_body_views_frames);
    if (zox_tst_body_views_stage == 0) {
        zox_tst_waiting = "the game and app to spawn a realm into";
        if (!zox_valid(local_game) || !zox_valid(main_app) || zox_tst_body_views_frames < 5) {
            return 0;
        }
        const char* seed_text = getenv("zox_tst_seed");
        const lint seed = seed_text && seed_text[0] ? atoll(seed_text) : 666;
        zox_tst_body_views_realm = spawn_realm(world, local_game, seed);
        zox_setv(zox_tst_body_views_realm, GenerateRealm, zox_generate_realm_start);
        zox_tst_body_views_stage = 1;
        zox_tst_body_views_frames = 0;
        return 0;
    }
    const entity realm = zox_tst_body_views_realm;
    if (zox_tst_body_views_stage == 1) {
        zox_tst_waiting = "the realm to generate its body parts";
        if (zox_getv(realm, GenerateRealm) || !zox_tst_shapes_find(world, realm, "chest") ||
            !zox_tst_shapes_find(world, realm, "head")) {
            return 0;
        }
        // the gear finishes a little after
        if (zox_tst_body_views_frames < 60) {
            return 0;
        }
        zox_tst_body_views_character = spawn_character3(world, prefab_character3_skeleton, realm, 0, 666, 0, 0,
            zox_tst_body_views_spot, quaternion_identity, "body_views");
        // dressed as the player is (character_player_equips_system), without the player's controls
        zox_add(zox_tst_body_views_character, PlayerCharacter);
        // on show, not playing: no terrain to be inside of, nothing to aim at, no crosshair (their systems want both)
        zox_remove(zox_tst_body_views_character, InsideBlock);
        zox_remove(zox_tst_body_views_character, RaycastRange);
        zox_remove(zox_tst_body_views_character, RaycastVoxelData);
        zox_tst_body_views_stage = 2;
        zox_tst_body_views_time = zox_current_time;
        zox_tst_body_views_frames = 0;
        return 0;
    }
    const entity character = zox_tst_body_views_character;
    if (!zox_valid(character)) {
        zox_tst_check(0, "the character is gone");
        return 1;
    }
    // held in the void, nothing to stand on
    zox_setv(character, Position3D, zox_tst_body_views_spot);
    zox_setv(character, Rotation3D, quaternion_identity);
    if (zox_has(character, Velocity3D)) {
        zox_setv(character, Velocity3D, float3_zero);
    }
    if (zox_tst_body_views_stage == 2) {
        zox_tst_waiting = "the body and gear to settle";
        // from its body built (slow under load: its bounds were still its prefab's 0.5)
        const entity skeleton = get_skeleton(world, character);
        const BoneLinks* bones = zox_valid(skeleton) ? zox_get(skeleton, BoneLinks) : NULL;
        // its mesh drawn too (meshing starved by the realm's models, the views shot the sky: the body undrawn)
        entity mesh = 0;
        iter meshes = zox_children(world, zox_valid(skeleton) ? skeleton : character);
        while (zox_children_next(meshes)) {
            for (int i = 0; i < meshes.count; i++) {
                mesh = zox_has(meshes.entities[i], SkeletonMesh) ? meshes.entities[i] : mesh;
            }
        }
        if (zox_getv(character, BodyDirty) != zox_generate_body_end || !bones || !bones->length || !zox_valid(mesh) ||
            !zox_getv(mesh, MeshRenderCount)) {
            zox_tst_body_views_time = zox_current_time;
        } else if (zox_tst_body_views_wear(world, realm, character)) {
            zox_tst_body_views_time = zox_current_time;
        }
        if (zox_current_time - zox_tst_body_views_time < zox_tst_body_views_settle) {
            return 0;
        }
        // round its middle, far enough its bounds fit (Bounds3D: half its size)
        const float3 target = zox_tst_body_views_spot;
        const float3 bounds = zox_getv(character, Bounds3D);
        const float radius = float3_length(bounds);
        const float fov = 50;
        const float distance = radius / sinf(fov * 0.5f * degreesToRadians) * 1.1f;
        const float3 directions[zox_tst_body_views_count] = {
            { 0, 0.15f, 1 },
            { 1, 0.15f, 0 },
            { 0, 0.15f, -1 },
            { 0.6f, 0.9f, 0.6f } };
        for (int i = 0; i < zox_tst_body_views_count; i++) {
            const float3 position = float3_add(target, float3_scale(float3_normalize(directions[i]), distance));
            const entity camera = spawn_viewport_camera(world, main_app, position, camera_look_at(position, target), fov,
                viewport_grid_cell(i, 2, 2));
            zox_setv(camera, Color, ((color) { 96, 96, 96, 255 }));
            zox_tst_body_views_cameras[i] = camera;
        }
        nohud = 1;
        const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
        if (zox_valid(game_view)) {
            zox_setv(game_view, Invisible, 1);
        }
        zox_log("[tst] body: half size [%.2f %.2f %.2f], views [%.2f] away", bounds.x, bounds.y, bounds.z, distance);
        // a humanoid fits 2 blocks tall and 1 wide (a door's way; XR plays one): blocks are 32 of its voxels
        const float block = 32 * vox_model_scale;
        zox_tst_check(bounds.y * 2 <= 2 * block + 0.001f, "the body is [%.3f] tall, over 2 blocks [%.3f]", bounds.y * 2, 2 * block);
        zox_tst_check(float_max(bounds.x, bounds.z) * 2 <= block + 0.001f, "the body is [%.3f] wide, over a block [%.3f]", float_max(bounds.x, bounds.z) * 2, block);
        zox_tst_body_views_stage = 3;
        zox_tst_body_views_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the body views' screenshot";
    if (zox_tst_body_views_stage == 3) {
        if (zox_tst_body_views_frames < 20) {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("body_views.bmp"));
        zox_tst_body_views_stage = 4;
        return 0;
    }
    if (zox_tst_body_views_stage == 4) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        for (byte i = 0; i < zox_tst_body_views_count; i++) {
            zox_delete(zox_tst_body_views_cameras[i]);
        }
        nohud = 0;
        zox_link(world, dbg_player, CharacterLink, character);
        zox_tst_body_views_parts = spawn_player_menu_body(world, dbg_player);
        zox_tst_body_views_stage = 5;
        return 0;
    }
    if (zox_tst_body_views_stage == 5) {
        const entity button = zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 0);
        const entity page = zox_valid(button) ? zox_getv(button, Target) : 0;
        if (!zox_tst_parts_page_drawn(world, page)) {
            zox_tst_waiting = "the real body's Parts page";
            return 0;
        }
        const entity content = zox_get_link(world, page, ListUILink);
        int body_count = 0, gear_in_body = 0, cooldown_overlays = 0, feet = 0, left_icons = 0, right_icons = 0;
        iter frames = zox_children(world, content);
        while (zox_children_next(frames)) {
            for (int i = 0; i < frames.count; i++) {
                const entity icon = zox_get_child_by_id(world, frames.entities[i], zox_id(Icon));
                const entity slot = zox_valid(icon) ? zox_get_link(world, icon, SlotLink) : 0;
                if (!zox_valid(slot)) {
                    continue;
                }
                body_count++;
                gear_in_body += zox_has(slot, EquipSlot);
                feet += zox_getv(slot, SlotType) == zox_slot_lfoot || zox_getv(slot, SlotType) == zox_slot_rfoot;
                if (zox_has(icon, LocalScale2)) {
                    const float x = zox_getv(icon, LocalScale2).x;
                    left_icons += zox_has(slot, PartSide) && zox_getv(slot, PartSide) == part_side_left && x > 0;
                    right_icons += zox_has(slot, PartSide) && zox_getv(slot, PartSide) == part_side_right && x < 0;
                }
                const entity overlay = zox_get_child_by_id(world, icon, zox_id(IconOverlay));
                cooldown_overlays += zox_valid(overlay) && !zox_getv(overlay, Invisible) && zox_getv(overlay, LocalScale1) != 0;
                const int2 at = zox_getv(frames.entities[i], LayoutPosition);
                const byte3 point = zox_getv(slot, PartPosition);
                const entity parent = zox_get_parent(world, slot);
                const entity data = zox_get_link(world, slot, DataLink);
                zox_log("[tst] Parts slot [%i] body [%i %i %i], layout [%i %i], parent slot [%i], data [%i], skill [%i], gear [%i]",
                    zox_getv(slot, SlotType), point.x, point.y, point.z, at.x, at.y,
                    zox_has(parent, SlotType) ? zox_getv(parent, SlotType) : -1,
                    zox_valid(data), zox_valid(data) && zox_has(data, Skill), zox_has(slot, EquipSlot));
            }
        }
        zox_tst_check(body_count == 17 && !gear_in_body && !cooldown_overlays,
            "the real Body page has [%i] slots, [%i] gear entries and [%i] cooldown overlays", body_count, gear_in_body, cooldown_overlays);
        zox_tst_check(feet == 2, "the real Body page has [%i] feet, expected 2", feet);
        zox_tst_check(left_icons > 0 && right_icons > 0,
            "the real Body page has [%i] left and [%i] mirrored right icons", left_icons, right_icons);
        const entity vertical = zox_get_child_by_id(world, page, zox_id(Scrollbar));
        zox_tst_check(zox_valid(vertical) && !zox_getv(vertical, Invisible),
            "the real Body page has no vertical scrollbar for its overflowing feet");
        const entity vertical_handle = zox_valid(vertical) ? zox_get_child_by_id(world, vertical, zox_id(ScrollbarHandle)) : 0;
        if (zox_valid(vertical_handle)) {
            zox_log("[tst] Parts vertical bar [%i %i], handle [%i %i] at [%i %i], range [%.1f %.1f], scroll [%i]",
                zox_getv(vertical, LayoutSize).x, zox_getv(vertical, LayoutSize).y,
                zox_getv(vertical_handle, LayoutSize).x, zox_getv(vertical_handle, LayoutSize).y,
                zox_getv(vertical_handle, LayoutPosition).x, zox_getv(vertical_handle, LayoutPosition).y,
                zox_getv(vertical_handle, SlideBounds).x, zox_getv(vertical_handle, SlideBounds).y,
                zox_has(content, ListScrollY) ? zox_getv(content, ListScrollY) : 0);
        }
        iter lines = zox_children(world, content);
        int body_lines = 0;
        while (zox_children_next(lines)) {
            for (int i = 0; i < lines.count; i++) {
                const entity line = lines.entities[i];
                if (!zox_has(line, Line2D)) {
                    continue;
                }
                body_lines++;
                if (body_lines == 1) {
                    const LayoutLinePoints* layout = zox_get(line, LayoutLinePoints);
                    const LinePoints2* rendered = zox_get(line, LinePoints2);
                    zox_log("[tst] Parts connector layout [%i %i -> %i %i], rendered [%.3f %.3f -> %.3f %.3f]",
                        layout->start.x, layout->start.y, layout->end.x, layout->end.y,
                        rendered->start.x, rendered->start.y, rendered->end.x, rendered->end.y);
                }
            }
        }
        zox_tst_check(body_lines == body_count - 1,
            "the real Body page has [%i] hierarchy lines for [%i] slots", body_lines, body_count);
        zox_tst_ui_capture("parts_actual.bmp");
        zox_tst_body_views_stage = 6;
        return 0;
    }
    if (zox_tst_body_views_stage == 6) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        static int activation_step;
        if (activation_step < 2) {
            zox_tst_body_views_touch(world, (int2) { 8, 8 }, activation_step == 0);
            activation_step++;
            zox_tst_waiting = "a finger tap to activate touchscreen input";
            return 0;
        }
        if (zox_getv(dbg_player, DeviceMode) != zox_device_mode_touchscreen) {
            zox_tst_body_views_touch(world, (int2) { 8, 8 }, 0);
            zox_tst_waiting = "the finger tap to activate touchscreen input";
            return 0;
        }
        const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
        const entity main_menu = zox_get_child_by_id(world, canvas, zox_id(MenuMain));
        if (zox_valid(main_menu)) {
            zox_delete(main_menu);
            return 0;
        }
        const entity button = zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 0);
        const entity page = zox_valid(button) ? zox_getv(button, Target) : 0;
        const entity content = zox_valid(page) ? zox_get_link(world, page, ListUILink) : 0;
        const entity bar = zox_valid(page) ? zox_get_child_by_id(world, page, zox_id(Scrollbar)) : 0;
        const entity handle = zox_valid(bar) ? zox_get_child_by_id(world, bar, zox_id(ScrollbarHandle)) : 0;
        zox_tst_check(zox_valid(handle) && zox_getv(handle, LayoutSize).y < zox_getv(bar, LayoutSize).y &&
            zox_getv(handle, SlideBounds).y > zox_getv(handle, SlideBounds).x,
            "the Body scrollbar has no proportional handle and travel range");
        if (!zox_valid(handle)) {
            return 1;
        }
        iter frames = zox_children(world, content);
        while (zox_children_next(frames)) {
            for (int i = 0; i < frames.count; i++) {
                const entity icon = zox_get_child_by_id(world, frames.entities[i], zox_id(Icon));
                const entity slot = zox_valid(icon) ? zox_get_link(world, icon, SlotLink) : 0;
                if (zox_valid(slot) && zox_getv(slot, SlotType) == zox_slot_core) {
                    zox_tst_body_views_scroll_frame = frames.entities[i];
                }
            }
        }
        if (!zox_valid(zox_tst_body_views_scroll_frame) ||
            !zox_tst_ui_pointer_position(world, canvas, handle, &zox_tst_body_views_scroll_point)) {
            zox_tst_waiting = "the Body scrollbar handle to receive the pointer";
            return 0;
        }
        zox_tst_body_views_scroll_start = zox_getv(zox_get_child_by_id(world, zox_tst_body_views_scroll_frame, zox_id(Icon)), Position2).y;
        zox_tst_body_views_touch(world, zox_tst_body_views_scroll_point, 1);
        zox_tst_body_views_stage = 8;
        return 0;
    }
    if (zox_tst_body_views_stage == 8) {
        zox_tst_body_views_touch(world, zox_tst_body_views_scroll_point, 1);
        const entity page = zox_getv(zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 0), Target);
        const entity handle = zox_get_child_by_id(world, zox_get_child_by_id(world, page, zox_id(Scrollbar)), zox_id(ScrollbarHandle));
        const entity target = zox_tst_touch_target(world, dbg_player);
        static entity last_target;
        static byte target_logged;
        if (!target_logged || target != last_target) {
            const entity pointer = zox_tst_touch_pointer(world, dbg_player);
            zox_log("[tst] Body touch target [%s:%llu] parent [%s], handle [%s:%llu], pointer [%s], at [%ix%i], wanted [%ix%i]",
                zox_getn(target), (unsigned long long) target, zox_getn(zox_get_parent(world, target)),
                zox_getn(handle), (unsigned long long) handle, zox_getn(pointer),
                zox_valid(pointer) ? zox_getv(pointer, ZevicePointerPosition).x : -1,
                zox_valid(pointer) ? zox_getv(pointer, ZevicePointerPosition).y : -1,
                zox_tst_body_views_scroll_point.x, zox_tst_body_views_scroll_point.y);
            last_target = target;
            target_logged = 1;
        }
        if (target != handle) {
            zox_tst_waiting = "the Body scrollbar handle under the pointer";
            return 0;
        }
        zox_tst_body_views_touch(world, zox_tst_body_views_scroll_point, 1);
        zox_tst_body_views_stage = 9;
        return 0;
    }
    if (zox_tst_body_views_stage == 9) {
        const entity page = zox_getv(zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 0), Target);
        const entity handle = zox_get_child_by_id(world, zox_get_child_by_id(world, page, zox_id(Scrollbar)), zox_id(ScrollbarHandle));
        zox_tst_body_views_touch(world, zox_tst_body_views_scroll_point, 1);
        if (zox_get_link(world, handle, DraggerLink) != dbg_player) {
            zox_tst_waiting = "the Body scrollbar handle to be grabbed";
            return 0;
        }
        zox_tst_body_views_scroll_point.y -= zox_getv(zox_get_parent(world, handle), LayoutSize).y;
        zox_tst_body_views_touch(world, zox_tst_body_views_scroll_point, 1);
        zox_tst_body_views_stage = 10;
        return 0;
    }
    if (zox_tst_body_views_stage == 10) {
        const entity page = zox_getv(zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 0), Target);
        const entity content = zox_get_link(world, page, ListUILink);
        const entity handle = zox_get_child_by_id(world, zox_get_child_by_id(world, page, zox_id(Scrollbar)), zox_id(ScrollbarHandle));
        zox_tst_body_views_touch(world, zox_tst_body_views_scroll_point, 1);
        if (zox_getv(content, ListScrollY) != (int) zox_getv(handle, SlideBounds).y) {
            zox_tst_waiting = "the dragged Body scrollbar to reach its bottom";
            return 0;
        }
        const float scrolled = zox_getv(zox_get_child_by_id(world, zox_tst_body_views_scroll_frame, zox_id(Icon)), Position2).y;
        zox_tst_check(scrolled > zox_tst_body_views_scroll_start &&
            zox_getv(handle, LayoutPosition).y == zox_getv(handle, LayoutConstraints).z &&
            zox_getv(handle, DraggableState) == zox_drag_mode_finger,
            "dragging the Body scrollbar did not move its content and handle to the bottom in finger mode");
        zox_tst_body_views_touch(world, zox_tst_body_views_scroll_point, 0);
        zox_tst_ui_capture("parts_scrolled.bmp");
        zox_tst_body_views_stage = 11;
        return 0;
    }
    if (zox_tst_body_views_stage == 11) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_touch_end();
        const entity gear = zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 1);
        zox_tst_click(world, dbg_player, gear);
        zox_tst_body_views_stage = 7;
        return 0;
    }
    if (zox_tst_body_views_stage == 7) {
        const entity gear = zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 1);
        const entity page = zox_valid(gear) ? zox_getv(gear, Target) : 0;
        if (!zox_tst_parts_page_drawn(world, page)) {
            zox_tst_waiting = "the real body's Gear page";
            return 0;
        }
        const int gear_count = zox_tst_parts_frame_count(world, page, zox_id(EquipFrame));
        int lines = 0, cooldown_overlays = 0;
        iter children = zox_children(world, zox_get_link(world, page, ListUILink));
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                lines += zox_has(children.entities[i], Line2D);
                const entity icon = zox_get_child_by_id(world, children.entities[i], zox_id(Icon));
                const entity overlay = zox_valid(icon) ? zox_get_child_by_id(world, icon, zox_id(IconOverlay)) : 0;
                cooldown_overlays += zox_valid(overlay) && !zox_getv(overlay, Invisible) && zox_getv(overlay, LocalScale1) != 0;
            }
        }
        // a hat, a shirt, armour and the back, shorts, and a pair each of shoes, leg, thigh, arm and shoulder guards,
        //  bracers and gloves
        zox_tst_check(gear_count == 19 && !lines && !cooldown_overlays,
            "the real Gear page has [%i] slots, [%i] hierarchy lines and [%i] cooldown overlays", gear_count, lines, cooldown_overlays);
        const entity body_button = zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 0);
        const entity body_page = zox_valid(body_button) ? zox_getv(body_button, Target) : 0;
        const entity body_content = zox_valid(body_page) ? zox_get_link(world, body_page, ListUILink) : 0;
        int visible_body_lines = 0;
        iter body_children = zox_children(world, body_content);
        while (zox_children_next(body_children)) {
            for (int i = 0; i < body_children.count; i++) {
                const entity child = body_children.entities[i];
                visible_body_lines += zox_has(child, Line2D) &&
                    (!zox_has(child, Invisible) || !zox_getv(child, Invisible));
            }
        }
        zox_tst_check(!visible_body_lines, "[%i] hidden Body connectors still render on the Gear page", visible_body_lines);
        zox_tst_ui_capture("gear_actual.bmp");
        zox_tst_body_views_stage = 12;
        return 0;
    }
    static entity hand_slot;
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (zox_tst_body_views_stage == 12) {
        const entity body = zox_get_child_by_id(world, character, zox_id(Body));
        entity_array_d* slots = create_entity_array_d(1);
        fetch_slots_body_parts(world, slots, body);
        hand_slot = find_slot_type(world, slots->data, slots->size, zox_slot_rhand);
        dispose_entity_array_d(slots);
        if (!zox_valid(hand_slot) || !zox_get_link(world, hand_slot, DataLink)) {
            zox_tst_check(0, "the generated body has no right hand to remove");
            return 1;
        }
        zox_delete(zox_tst_body_views_parts);
        zox_set_link(world, hand_slot, DataLink, 0);
        zox_setv(character, BodyDirty, zox_generate_body_start);
        zox_tst_body_views_stage = 13;
        return 0;
    }
    if (zox_tst_body_views_stage == 13) {
        zox_tst_waiting = "the character to rebuild without its right hand";
        if (zox_getv(character, BodyDirty) || zox_get_link(world, dbg_player, PartsWindowLink)) {
            return 0;
        }
        zox_tst_body_views_parts = spawn_player_menu_body(world, dbg_player);
        zox_tst_body_views_stage = 14;
        return 0;
    }
    if (zox_tst_body_views_stage == 14) {
        const entity button = zox_tst_parts_tab_button(world, zox_tst_body_views_parts, 0);
        const entity page = zox_valid(button) ? zox_getv(button, Target) : 0;
        zox_tst_waiting = "the reopened Body diagram to draw";
        if (!zox_tst_parts_page_drawn(world, page)) {
            return 0;
        }
        const entity content = zox_get_link(world, page, ListUILink);
        entity icons[17];
        const uint count = zox_get_children_by_id_recursive(world, content, icons, 17, zox_id(Icon), 0);
        int2 positions[17] = { 0 };
        entity empty_hand = 0;
        for (uint i = 0; i < count; i++) {
            const entity slot = zox_get_link(world, icons[i], SlotLink);
            const byte type = zox_getv(slot, SlotType);
            if (type < 17) {
                positions[type] = zox_getv(zox_get_parent(world, icons[i]), LayoutPosition);
            }
            if (slot == hand_slot && !zox_get_link(world, icons[i], DataLink)) {
                empty_hand = icons[i];
            }
        }
        zox_tst_check(count == 17 && zox_valid(empty_hand), "the rebuilt Body diagram lost a slot");
        zox_tst_check(positions[zox_slot_head].y > positions[zox_slot_lshoulder].y &&
            positions[zox_slot_head].y > positions[zox_slot_rshoulder].y &&
            positions[zox_slot_rhand].y < positions[zox_slot_rforearm].y,
            "the rebuilt Body diagram lost its head, shoulder or hand alignment");
        zox_tst_ui_capture("parts_hand_removed.bmp");
        zox_tst_body_views_stage = 15;
        return 0;
    }
    return 1;
}

void zox_tst_body_views_check(ecs* world) {
    // the body's voxels, front and side, with where its clothes sit (as tst clothes logs)
    const entity character = zox_tst_body_views_character;
    const entity chest_slot = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(Body)) : 0;
    if (zox_valid(chest_slot)) {
        zox_tst_cloth clothes[zox_tst_clothes_max];
        int count = 0;
        zox_tst_clothes_find(world, chest_slot, clothes, &count);
        for (int i = 0; i < count; i++) {
            if (zox_valid(clothes[i].item)) {
                const byte3 p = zox_getv(clothes[i].slot, PartPosition), sz = zox_getv(clothes[i].slot, PartSize);
                zox_log("[tst] cloth [%s] at [%ix%ix%i] size [%ix%ix%i]", zox_getn(clothes[i].item), p.x, p.y, p.z, sz.x, sz.y, sz.z);
                // centred over what it covers on x and z (the slot's parent holds the part)
                //  (a shirt sized before its model finished came out 64 deep, flush with the chest's back)
                const entity over = zox_get_parent(world, clothes[i].slot);
                if (zox_valid(over) && zox_has(over, PartPosition) && zox_valid(zox_get_link(world, over, DataLink))) {
                    const byte3 op = zox_getv(over, PartPosition), os = zox_getv(over, PartSize);
                    const int dx = abs((2 * p.x + sz.x) - (2 * op.x + os.x));
                    const int dz = abs((2 * p.z + sz.z) - (2 * op.z + os.z));
                    zox_tst_check(dx <= 2 && dz <= 2, "[%s] isn't centred over its part: off by [%.1f] x, [%.1f] z",
                        zox_getn(clothes[i].item), dx / 2.0f, dz / 2.0f);
                }
            }
        }
        zox_tst_clothes_log_parts(world, chest_slot);
        zox_tst_clothes_log_body(world, character, clothes, count);
    }
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("body_views.bmp"), &size);
    zox_tst_check(pixels, "no screenshot [%s]", zox_tst_path("body_views.bmp"));
    if (!pixels) {
        return;
    }
    // the middle half of each view isn't all its background: its corner's colour (the void's dark sky, its grain),
    //  a pixel the character's if far off it (the grain's ±25 passed as the character: the body undrawn)
    const int2 half = { size.x / 2, size.y / 2 };
    for (int i = 0; i < zox_tst_body_views_count; i++) {
        const int2 corner = { (i % 2) * half.x, (i / 2) * half.y };
        int sum[3] = { 0 }, samples = 0;
        for (int y = corner.y + 4; y < corner.y + 20; y++) {
            for (int x = corner.x + 4; x < corner.x + 20; x++) {
                const byte* p = zox_tst_pixel(pixels, size, x, y);
                for (int k = 0; k < 3; k++) {
                    sum[k] += p[k];
                }
                samples++;
            }
        }
        const byte background[3] = { sum[0] / samples, sum[1] / samples, sum[2] / samples };
        int drawn = 0, total = 0;
        for (int y = corner.y + half.y / 4; y < corner.y + half.y * 3 / 4; y++) {
            for (int x = corner.x + half.x / 4; x < corner.x + half.x * 3 / 4; x++) {
                drawn += zox_tst_pixel_difference(zox_tst_pixel(pixels, size, x, y), background) > 48;
                total++;
            }
        }
        zox_log("[tst] view [%s]: [%.1f%%] of its middle is the character", zox_tst_body_views_names[i], 100.0f * drawn / total);
        zox_tst_check(drawn * 10 > total, "view [%s] didn't draw the character", zox_tst_body_views_names[i]);
    }
    free(pixels);
}

void zox_tsts_body_views(ecs* world) {
    zox_tst_add("body_views", zox_tst_body_views_ready, zox_tst_body_views_check, 120);
    zox_tst_set_args("body_views", "--window 128x128");
    zox_tst_set_game("body_views");
    zox_tst_set_setup("body_views", NULL, 1);
}

#endif
