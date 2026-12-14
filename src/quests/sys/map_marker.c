// a quest giver's marker on a map (its CharacterLink, maps/ins/npc_marker.c): a ! or ? over it (none once handed in),
//  as the marker over its head (fun/marker.c)
void map_quest_marker_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity npc = zox_get_link(world, e, CharacterLink);
        if (!zox_valid(npc) || !zox_has(npc, QuestGiver)) {
            continue;
        }
        const entity user_quest = get_players_user_quest(world, npc);
        const char* shown = get_quest_marker_text(world, user_quest);
        const color fill = get_quest_marker_fill(world, user_quest);
        const entity text = zox_get_child_by_id(world, e, zox_id(Text));
        if (!zox_valid(text)) {
            const entity label = spawn_text(world, prefab_text, e, int2_zero, float2_half, 3 * ui_scale,
                zox_alignment_centre, (byte2) { 0, 0 }, shown ? shown : "", fill, color_black);
            zox_setv(label, Layer, zox_getv(e, Layer) + 1);
            continue;
        }
        set_entity_text(world, text, shown ? shown : "");
        set_entity_text_fill(world, text, fill);
    }
    zox_sys_on_end();
} zoxd_system(map_quest_marker_system);
