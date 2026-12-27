// tst: realm_generate, zoxel's realm goes through every step of its generation, each after what it reads
//  - a bare realm (the realm prefab, its seed) started generating, no game or terrain
//  - each frame: the frame each step's data is first there (its theme, biomes and their blocks, suns, shapes, stats,
//    blocks indexed, skills, the cookie, the head, the top hat, the chicken head, characters, quests, dialogues, music)
//  - order: each step's data after the data it reads (gam/zoxel/<module>/sys, doc/plans/realm_generate.md's table)
//  - done: every block in BlockLinks an item and found by its persistent ID, the quests' rewards linked, a dialogue a quest, a
//    sword its slash; the frames to a done realm and its blocks' order (a sum of their keys by index) logged
//  - run: bash bsh/tst.sh realm_generate
#define zox_tst_rgn_seed 1234
#define zox_tst_rgn_frames_max 200
typedef enum {
    zox_tst_rgn_theme, zox_tst_rgn_biomes, zox_tst_rgn_biome_blocks, zox_tst_rgn_sun, zox_tst_rgn_shapes,
    zox_tst_rgn_stats, zox_tst_rgn_blocks, zox_tst_rgn_skills, zox_tst_rgn_cookie, zox_tst_rgn_block_items,
    zox_tst_rgn_head, zox_tst_rgn_top_hat, zox_tst_rgn_chicken_head, zox_tst_rgn_characters, zox_tst_rgn_quests,
    zox_tst_rgn_dialogues, zox_tst_rgn_music, zox_tst_rgn_count
} zox_tst_rgn_step;
static const char* zox_tst_rgn_names[] = { "theme", "biomes", "biome blocks", "sun", "shapes", "stats", "blocks",
    "skills", "cookie", "block items", "head", "top hat", "chicken head", "characters", "quests", "dialogues", "music" };
static entity zox_tst_rgn_realm = 0;
static int zox_tst_rgn_frames = 0, zox_tst_rgn_done = 0;
static int zox_tst_rgn_at[zox_tst_rgn_count];    // the frame each step's data was first there, 0 till then

// the blocks its biomes are made of, linked
static inline uint zox_tst_rgn_count_biome_blocks(ecs* world, entity realm) {
    uint count = 0;
    const BiomeLinks* biomes = zox_get(realm, BiomeLinks);
    for (int i = 0; i < biomes->length; i++) {
        count += zox_get(biomes->value[i], BlockLinks)->length;
    }
    return count;
}

static inline byte zox_tst_rgn_there(ecs* world, entity realm, zox_tst_rgn_step step) {
    switch (step) {
        case zox_tst_rgn_theme: return zox_valid(zox_get_child_by_id(world, realm, zox_id(ColorTheme)));
        case zox_tst_rgn_biomes: return zox_get(realm, BiomeLinks)->length > 0;
        case zox_tst_rgn_biome_blocks: return zox_tst_rgn_count_biome_blocks(world, realm) > 0;
        case zox_tst_rgn_sun: return zox_valid(zox_get_child_by_id(world, realm, zox_id(Sun)));
        case zox_tst_rgn_shapes: return zox_valid(child_named(world, realm, zox_id(Shape3), "box"));
        case zox_tst_rgn_stats: return zox_valid(zox_get_child_by_id(world, realm, zox_id(StatHealth)));
        case zox_tst_rgn_blocks: return zox_get(realm, BlockLinks)->length > 0;
        case zox_tst_rgn_skills: return zox_valid(zox_get_child_by_id(world, realm, zox_id(Skill)));
        case zox_tst_rgn_cookie: return zox_valid(child_named(world, realm, zox_id(Item), "cookie"));
        case zox_tst_rgn_block_items: return zox_valid(zox_get_child_by_id(world, realm, zox_id(ItemBlock)));
        case zox_tst_rgn_head: return zox_valid(child_named(world, realm, zox_id(Head), "head"));
        case zox_tst_rgn_top_hat: return zox_valid(child_named(world, realm, zox_id(Item), "top hat"));
        case zox_tst_rgn_chicken_head: return zox_valid(child_named(world, realm, zox_id(Head), "chicken head"));
        case zox_tst_rgn_characters: return zox_get_links_count(world, realm, CharacterLinks) > 0;
        case zox_tst_rgn_quests: return zox_valid(zox_get_child_by_id(world, realm, zox_id(Quest)));
        case zox_tst_rgn_dialogues: return zox_valid(zox_get_child_by_id(world, realm, zox_id(QuestDialogue)));
        case zox_tst_rgn_music: return zox_valid(zox_get_child_by_id(world, realm, zox_id(Playlist)));
        default: return 0;
    }
}

byte zox_tst_realm_generate_ready(ecs* world) {
    zox_tst_waiting = "the realm to generate";
    if (!zox_tst_rgn_realm) {
        zox_tst_rgn_realm = zox_ins(world, prefab_realm);
        zox_setv(zox_tst_rgn_realm, Seed, zox_tst_rgn_seed);
        realm_generate_start(world, zox_tst_rgn_realm);
        return 0;
    }
    const entity realm = zox_tst_rgn_realm;
    zox_tst_rgn_frames++;
    zox_tst_progress(zox_tst_rgn_frames);
    for (int i = 0; i < zox_tst_rgn_count; i++) {
        if (!zox_tst_rgn_at[i] && zox_tst_rgn_there(world, realm, i)) {
            zox_tst_rgn_at[i] = zox_tst_rgn_frames;
        }
    }
    if (!zox_tst_rgn_done && !realm_generating(world, realm)) {
        zox_tst_rgn_done = zox_tst_rgn_frames;
    }
    // a few frames past done: nothing late
    return (zox_tst_rgn_done && zox_tst_rgn_frames >= zox_tst_rgn_done + 5) || zox_tst_rgn_frames > zox_tst_rgn_frames_max;
}

// a step's data after another's, the one it reads
static inline void zox_tst_rgn_after(zox_tst_rgn_step step, zox_tst_rgn_step read) {
    const int* at = zox_tst_rgn_at;
    zox_tst_check(at[step] > at[read], "[%s] (frame %i) not after [%s] (frame %i), which it reads", zox_tst_rgn_names[step],
        at[step], zox_tst_rgn_names[read], at[read]);
}

void zox_tst_realm_generate_check(ecs* world) {
    const entity realm = zox_tst_rgn_realm;
    const int* at = zox_tst_rgn_at;
    char frames[512];
    int length = 0;
    for (int i = 0; i < zox_tst_rgn_count; i++) {
        length += snprintf(frames + length, sizeof(frames) - length, " %s [%i]", zox_tst_rgn_names[i], at[i]);
    }
    // the blocks' order: a sum of each one's persistent ID and seed, hashed, times its index
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    ulong order = 0;
    int unitemed = 0, lost = 0;
    for (int i = 0; i < blocks->length; i++) {
        const entity block = blocks->value[i];
        const char* id = zox_get_name(block);
        lost += !id || strncmp(id, "block_", 6) || zox_lookup_child(world, realm, id) != block;
        char key[128];
        snprintf(key, sizeof(key), "%s %li", id ? id : "-", zox_has(block, Seed) ? (long) zox_getv(block, Seed) : 0l);
        ulong h = 5381;
        for (const char* c = key; *c; c++) {
            h = h * 33 + (byte) *c;
        }
        order += h * (ulong) (i + 1);
        if (!zox_has(block, BlockFiller) && !zox_has(block, BlockWaterFlowing) && !zox_valid(zox_get_link(world, block, ItemLink))) {
            unitemed++;
        }
    }
    const uint biome_blocks = zox_tst_rgn_count_biome_blocks(world, realm);
    zox_log("[tst] [metric] realm_generate done at frame [%i], data at frames:%s", zox_tst_rgn_done, frames);
    zox_log("[tst] [metric] realm_generate blocks [%i] (biomes' [%u]) order [%lu]", blocks->length, biome_blocks, order);
    zox_tst_check(zox_tst_rgn_done, "the realm never finished generating in [%i] frames", zox_tst_rgn_frames_max);
    for (int i = 0; i < zox_tst_rgn_count; i++) {
        zox_tst_check(at[i], "the realm's [%s] never made", zox_tst_rgn_names[i]);
        zox_tst_check(at[i] <= zox_tst_rgn_done, "the realm's [%s] made at frame [%i], after it was done [%i]",
            zox_tst_rgn_names[i], at[i], zox_tst_rgn_done);
    }
    // each step after what it reads
    zox_tst_rgn_after(zox_tst_rgn_stats, zox_tst_rgn_theme);
    zox_tst_rgn_after(zox_tst_rgn_biome_blocks, zox_tst_rgn_blocks);
    zox_tst_rgn_after(zox_tst_rgn_blocks, zox_tst_rgn_theme);
    zox_tst_rgn_after(zox_tst_rgn_skills, zox_tst_rgn_stats);
    zox_tst_rgn_after(zox_tst_rgn_cookie, zox_tst_rgn_stats);
    zox_tst_rgn_after(zox_tst_rgn_cookie, zox_tst_rgn_blocks);
    zox_tst_rgn_after(zox_tst_rgn_block_items, zox_tst_rgn_blocks);
    zox_tst_rgn_after(zox_tst_rgn_block_items, zox_tst_rgn_biome_blocks);
    zox_tst_rgn_after(zox_tst_rgn_head, zox_tst_rgn_shapes);
    zox_tst_rgn_after(zox_tst_rgn_top_hat, zox_tst_rgn_shapes);
    zox_tst_rgn_after(zox_tst_rgn_top_hat, zox_tst_rgn_skills);
    zox_tst_rgn_after(zox_tst_rgn_chicken_head, zox_tst_rgn_head);
    zox_tst_rgn_after(zox_tst_rgn_characters, zox_tst_rgn_chicken_head);
    zox_tst_rgn_after(zox_tst_rgn_quests, zox_tst_rgn_characters);
    zox_tst_rgn_after(zox_tst_rgn_quests, zox_tst_rgn_top_hat);
    zox_tst_rgn_after(zox_tst_rgn_quests, zox_tst_rgn_cookie);
    zox_tst_rgn_after(zox_tst_rgn_dialogues, zox_tst_rgn_quests);
    // what they read was there: every block an item, quests' rewards, a dialogue a quest
    zox_tst_check(biome_blocks, "the realm's biomes have no blocks");
    // every block numbered, however many children the realm has
    const uint realm_blocks = zox_get_children_count_by_id(world, realm, zox_id(Block));
    zox_tst_check((uint) blocks->length == realm_blocks && realm_blocks < 256, "[%i] blocks numbered of the realm's [%u]",
        blocks->length, realm_blocks);
    zox_tst_check(!lost, "[%i] of [%i] blocks aren't found by their persistent ID", lost, blocks->length);
    zox_tst_check(!unitemed, "[%i] of [%i] blocks have no item (made before them)", unitemed, blocks->length);
    const entity find = child_named(world, realm, zox_id(Quest), "find a town");
    const entity collector = child_named(world, realm, zox_id(Quest), "cookie collector");
    const entity cookie = child_named(world, realm, zox_id(Item), "cookie");
    const entity top_hat = child_named(world, realm, zox_id(Item), "top hat");
    zox_tst_check(zox_valid(find) && zox_get_link(world, find, QuestRewardLink) == cookie,
        "the find a town quest isn't rewarded with the cookie");
    zox_tst_check(zox_valid(collector) && zox_get_link(world, collector, QuestRewardLink) == top_hat,
        "the cookie collector quest isn't rewarded with the top hat");
    zox_tst_check(zox_valid(collector) && zox_get_link(world, collector, TextureLink) &&
        zox_get_link(world, collector, TextureLink) == zox_get_link(world, cookie, TextureLink), "the cookie collector quest's icon isn't the cookie's");
    const uint quests = zox_get_children_count_by_id(world, realm, zox_id(Quest));
    const uint dialogues = zox_get_children_count_by_id(world, realm, zox_id(QuestDialogue));
    const uint data_quests = sizeof(realm_quests) / sizeof(realm_quests[0]);
    zox_tst_check(quests == data_quests + 1, "[%u] quests, not [%u] (its slime's too)", quests, data_quests + 1);
    zox_tst_check(dialogues == data_quests, "[%u] quest dialogues, not one a quest [%u]", dialogues, data_quests);
    const entity sword = zox_get_child_by_id(world, realm, zox_id(Sword));
    zox_tst_check(zox_valid(sword) && zox_valid(zox_get_link(world, sword, WieldSkill)), "the realm's sword has no slash");
    zox_tst_check(zox_valid(sword) && zox_has(sword, EquipItem), "the realm's sword can't be put back in its gear slot");
}

// tst: realm_restart, a realm told to start while it still generates is held, then made again once it's done
//  - a bare realm started, then twice more while it generates (one start held, not two)
//  - at once: held (RealmGeneratePending), its work unchanged; every frame till the end it reads as generating
//  - done: its first run ended before the second began, one more run only, nothing held
//  - run: bash bsh/tst.sh realm_restart
static entity zox_tst_rrs_realm = 0;
static int zox_tst_rrs_frames = 0, zox_tst_rrs_held_frames = 0, zox_tst_rrs_stats_first = 0;
static byte zox_tst_rrs_held = 0;

byte zox_tst_realm_restart_ready(ecs* world) {
    zox_tst_waiting = "the realm to generate twice";
    if (!zox_tst_rrs_realm) {
        zox_tst_rrs_realm = zox_ins(world, prefab_realm);
        zox_setv(zox_tst_rrs_realm, Seed, zox_tst_rgn_seed);
        realm_generate_start(world, zox_tst_rrs_realm);
        return 0;
    }
    const entity realm = zox_tst_rrs_realm;
    zox_tst_progress(++zox_tst_rrs_frames);
    if (zox_tst_rrs_frames <= 2) {
        const byte generating = realm_generating(world, realm);
        realm_generate_start(world, realm);
        zox_tst_rrs_held += generating && zox_has(realm, RealmGeneratePending);
        return 0;
    }
    if (zox_has(realm, RealmGeneratePending)) {
        zox_tst_rrs_held_frames++;
        zox_tst_rrs_stats_first = zox_get_children_count_by_id(world, realm, zox_id(StatHealth));
    }
    return !realm_generating(world, realm) || zox_tst_rrs_frames > 2 * zox_tst_rgn_frames_max;
}

void zox_tst_realm_restart_check(ecs* world) {
    const entity realm = zox_tst_rrs_realm;
    const int stats = zox_get_children_count_by_id(world, realm, zox_id(StatHealth));
    const uint suns = zox_get_children_count_by_id(world, realm, zox_id(Sun));
    zox_log("[tst] [metric] realm_restart done at frame [%i], held for [%i], health stats [%i] then [%i]", zox_tst_rrs_frames,
        zox_tst_rrs_held_frames, zox_tst_rrs_stats_first, stats);
    zox_tst_check(zox_tst_rrs_held == 2, "[%i] of 2 starts held while it generated", zox_tst_rrs_held);
    zox_tst_check(!realm_generating(world, realm), "still generating after [%i] frames", zox_tst_rrs_frames);
    zox_tst_check(!zox_getv(realm, GenerateCounter), "its counter ended at [%i], not 0", zox_getv(realm, GenerateCounter));
    zox_tst_check(zox_tst_rrs_held_frames > 0 && zox_tst_rrs_stats_first == 1,
        "its first run made [%i] health stats, not 1, before it started again", zox_tst_rrs_stats_first);
    zox_tst_check(stats == 1, "[%i] health stats, not 1", stats);
    zox_tst_check(suns == 1, "[%i] suns, its old one not gone", suns);
}

void zox_tsts_realm_generate(ecs* world) {
    zox_tst_add("realm_generate", zox_tst_realm_generate_ready, zox_tst_realm_generate_check, 60);
    zox_tst_set_app("realm_generate");
    zox_tst_add("realm_restart", zox_tst_realm_restart_ready, zox_tst_realm_restart_check, 60);
    zox_tst_set_app("realm_restart");
}
