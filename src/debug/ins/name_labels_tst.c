// tst: name_labels (desktop) and xr_name_labels (the simulator), each npc near the player has one name label, and
//  villagers their own names (all had their kind's: two near each other looked one label drawn twice, Quest)
//  - a whole world: the player in its start town, its npcs labelled; moved far off (labels deleted), and back
//  - a name label: a 3D canvas following a character, not its marker or healthbar
//  - run: bash bsh/tst.sh name_labels, bash bsh/tst.sh xr_name_labels
#define zox_tst_nl_max 256
int zox_tst_nl_stage = 0;
int zox_tst_nl_frames = 0;
float3 zox_tst_nl_home;
int zox_tst_nl_labelled[3];     // npcs labelled: in town, far off, back in town
int zox_tst_nl_most[3];         // the most labels on one npc
int zox_tst_nl_same[3];         // pairs of labelled villagers with the same name
int zox_tst_nl_tree = 0;        // the most entities in one name label (its canvas and all under it)
int zox_tst_nl_drawn = 0;       // and its elements drawn (Element3: a draw each, twice with its depth pass)

// e and the entities under it, and its elements among them
static int zox_tst_nl_tree_count(ecs* world, entity e, int* elements) {
    int count = 1;
    *elements += zox_has(e, Element3);
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_tst_nl_tree_count(world, it.entities[i], elements);
        }
    }
    return count;
}

// each labelled character's name labels: the npcs labelled, the most on one, the villager pairs named the same
static void zox_tst_nl_count(ecs* world, int stage) {
    entity characters[zox_tst_nl_max];
    int counts[zox_tst_nl_max];
    int count = 0;
    zox_each_begin(UITrail);
        const entity target = zox_get_link(world, e, FollowTargetLink);
        if (!zox_valid(target) || !zox_has(target, Character) || zox_get_link(world, target, MarkerLink) == e ||
            zox_get_link(world, target, HealthbarLink) == e) {
            continue;
        }
        int i = 0;
        while (i < count && characters[i] != target) {
            i++;
        }
        if (i == count && count < zox_tst_nl_max) {
            characters[count] = target;
            counts[count++] = 0;
        }
        if (i < count) {
            counts[i]++;
        }
        int elements = 0;
        const int tree = zox_tst_nl_tree_count(world, e, &elements);
        if (tree > zox_tst_nl_tree) {
            zox_tst_nl_tree = tree;
            zox_tst_nl_drawn = elements;
        }
    zox_each_end();
    zox_tst_nl_labelled[stage] = count;
    zox_tst_nl_most[stage] = 0;
    zox_tst_nl_same[stage] = 0;
    for (int i = 0; i < count; i++) {
        zox_tst_nl_most[stage] = int_max(zox_tst_nl_most[stage], counts[i]);
        for (int j = i + 1; j < count && zox_has(characters[i], Villager); j++) {
            zox_tst_nl_same[stage] += zox_has(characters[j], Villager) && !strcmp(zox_get(characters[i], ZoxName)->value, zox_get(characters[j], ZoxName)->value);
        }
    }
    zox_log("[tst] name_labels: stage [%i] npcs labelled [%i] most on one [%i] pairs named the same [%i]", stage,
        count, zox_tst_nl_most[stage], zox_tst_nl_same[stage]);
    zox_log("[tst] [metric] name_labels: the most entities in a label [%i], its elements drawn [%i]", zox_tst_nl_tree,
        zox_tst_nl_drawn);
}

// the player in town, far off, then back: 150 frames each, counted at their end
static byte zox_tst_nl_walk(ecs* world, entity character) {
    const int f = ++zox_tst_nl_frames;
    zox_tst_progress(zox_tst_nl_stage * 1000 + f);
    if (f == 1) {
        if (zox_tst_nl_stage == 0) {
            zox_tst_nl_home = zox_getv(character, Position3D);
        }
        const float3 away = float3_add(zox_tst_nl_home, (float3) { 48, 0, 0 });
        zox_setv(character, Position3D, zox_tst_nl_stage == 1 ? away : zox_tst_nl_home);
        zox_setv(character, Velocity3D, float3_zero);
    }
    if (f < 150) {
        return 0;
    }
    zox_tst_nl_count(world, zox_tst_nl_stage);
    zox_tst_nl_frames = 0;
    return ++zox_tst_nl_stage == 3;
}

static byte zox_tst_name_labels_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    return zox_tst_nl_walk(world, zox_get_link(world, zox_players[0], CharacterLink));
}

static byte zox_tst_xr_name_labels_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    if (!zox_valid(character)) {
        zox_tst_waiting = "the player's character";
        return 0;
    }
    return zox_tst_nl_walk(world, character);
}

static void zox_tst_name_labels_check(ecs* world) {
    // a canvas, its frame and its text: one mesh from a glyph map (texts' TextGlyphMap), not a glyph entity a letter
    zox_tst_check(zox_tst_nl_tree > 0 && zox_tst_nl_tree <= 3, "a name label is [%i] entities", zox_tst_nl_tree);
    for (int stage = 0; stage < 3; stage += 2) {
        zox_tst_check(zox_tst_nl_labelled[stage] > 1, "stage [%i]: under two npcs in town have name labels", stage);
        zox_tst_check(zox_tst_nl_most[stage] == 1, "stage [%i]: an npc has [%i] name labels", stage, zox_tst_nl_most[stage]);
        // seeds 0 to 10000 can share a name now and then, every villager did
        zox_tst_check(zox_tst_nl_same[stage] * 4 <= zox_tst_nl_labelled[stage], "stage [%i]: [%i] villager pairs of [%i] npcs share a name",
            stage, zox_tst_nl_same[stage], zox_tst_nl_labelled[stage]);
    }
}
