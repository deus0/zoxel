// tst: map_quest_marker, a quest giver's marker on a map shows its quest's state (map_quest_marker_system)
//  - bare: a map's body (an entity with a layer), a quest giver (a villager npc giving no quest yet) and a villager, a
//      marker each on it (spawn_map_npc_marker)
//  - the giver's marker gets a yellow ! (it has a quest to give, as over its head), the villager's no text
static entity zox_tst_mq_markers[2];
static int zox_tst_mq_frames = 0;

static byte zox_tst_map_quest_marker_ready(ecs* world) {
    if (++zox_tst_mq_frames == 1) {
        const entity body = zox_new();
        zox_setv(body, Layer, 1);
        for (int i = 0; i < 2; i++) {
            const entity npc = zox_new();
            zox_add(npc, Npc);
            zox_add(npc, Villager);
            zox_setv(npc, Position3D, float3_zero);
            if (!i) {
                zox_add(npc, QuestGiver);
            }
            zox_tst_mq_markers[i] = spawn_map_npc_marker(world, body, npc);
        }
    }
    return zox_tst_mq_frames >= 6;
}

static void zox_tst_map_quest_marker_check(ecs* world) {
    const entity text = zox_get_child_by_id(world, zox_tst_mq_markers[0], zox_id(Text));
    zox_tst_check(zox_valid(text) && is_zext((TextData*) zox_get(text, TextData), quest_marker_available),
        "the quest giver's map marker doesn't show [%s]", quest_marker_available);
    zox_tst_check(zox_valid(text) && color_equal(zox_getv(text, FontFillColor), quest_marker_fill),
        "the quest giver's map marker is the wrong colour");
    zox_tst_check(!zox_valid(zox_get_child_by_id(world, zox_tst_mq_markers[1], zox_id(Text))),
        "the villager's map marker has a text");
}
