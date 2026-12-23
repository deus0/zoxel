// tst: region_generate, a region goes through every module's work (src/_/fun/generate.c), towns after mountains
//  - a region of the explicit world's terrain (world_only.c, no player or streaming) given core Generating: each
//    module's observer adds its work tag and counts it (GenerateCounter), its system ends it
//  - at once: all 5 tags (GenerateMountains, GenerateTowns, GenerateDungeons, GeneratePopulation, GenerateCaves), its counter 5
//  - each frame: the frame each tag went, and the region's mountains the frame its first town is there
//  - done: every tag gone, its counter 0, no Generating; mountains, towns and a population map made
//  - towns after mountains: their tag went after the mountains' (towns' query waits on !GenerateMountains), every
//    mountain there as the first town came, no town over a mountain (its towns read the mountains' zones)
//  - dungeons and population ended no sooner than the towns they wait on
//  - caves ended after them all (their mouths keep off what the others place)
//  - run: bash bsh/tst.sh region_generate
#define zox_tst_rg_seed 4243       // one with a mountain
#define zox_tst_rg_tags 5
static entity zox_tst_rg_region = 0;
static int zox_tst_rg_frames = 0;
static byte zox_tst_rg_counter_start = 0, zox_tst_rg_tags_start = 0;
static int zox_tst_rg_gone[zox_tst_rg_tags];        // the frame each tag went, 0 till then
static int zox_tst_rg_mountains_at_town = -1;       // the region's mountains the frame its first town was there

static inline entity zox_tst_rg_tag(byte i) {
    const entity tags[zox_tst_rg_tags] = { zox_id(GenerateMountains), zox_id(GenerateTowns), zox_id(GenerateDungeons),
        zox_id(GeneratePopulation), zox_id(GenerateCaves) };
    return tags[i];
}

static inline uint zox_tst_rg_children(ecs* world, entity tag, entity* children) {
    return zox_get_children_by_id(world, zox_tst_rg_region, children, zox_children_capacity, tag);
}

byte zox_tst_region_generate_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    if (!zox_tst_rg_region) {
        const int length = octree_size(zox_getv(terrain, NodeDepth)) * region_dividor;
        const int2 position = { 0, 0 };      // the world's middle, always settled (towns/fun/settled.c)
        zox_tst_rg_region = spawn_region(world, prefab_region, terrain, zox_tst_rg_seed, position, int2_one,
            int2_scale1(position, length), int2_single(length));
        zox_tst_generate_from(world, zox_tst_rg_region, NULL, 0);
        zox_tst_rg_counter_start = zox_getv(zox_tst_rg_region, GenerateCounter);
        for (byte i = 0; i < zox_tst_rg_tags; i++) {
            zox_tst_rg_tags_start += zox_has_id(zox_tst_rg_region, zox_tst_rg_tag(i));
        }
        zox_tst_waiting = "the region's modules' work";
        return 0;
    }
    zox_tst_rg_frames++;
    zox_tst_progress(zox_tst_rg_frames);
    for (byte i = 0; i < zox_tst_rg_tags; i++) {
        if (!zox_tst_rg_gone[i] && !zox_has_id(zox_tst_rg_region, zox_tst_rg_tag(i))) {
            zox_tst_rg_gone[i] = zox_tst_rg_frames;
        }
    }
    entity children[zox_children_capacity];
    if (zox_tst_rg_mountains_at_town < 0 && zox_tst_rg_children(world, zox_id(Town), children)) {
        zox_tst_rg_mountains_at_town = zox_tst_rg_children(world, zox_id(Mountain), children);
    }
    return !zox_has(zox_tst_rg_region, Generating) || zox_tst_rg_frames > 300;
}

void zox_tst_region_generate_check(ecs* world) {
    const entity region = zox_tst_rg_region;
    entity mountains[zox_children_capacity], towns[zox_children_capacity], dungeons[zox_children_capacity];
    const uint mountains_count = zox_tst_rg_children(world, zox_id(Mountain), mountains);
    const uint towns_count = zox_tst_rg_children(world, zox_id(Town), towns);
    const uint dungeons_count = zox_tst_rg_children(world, zox_id(Dungeon), dungeons);
    const int population = zox_get(region, PopulationMap)->length;
    const int* gone = zox_tst_rg_gone;
    zox_log("[tst] [metric] region_generate counter [%i] tags [%i] at start, frames [%i], tags gone at frames: "
        "mountains [%i] towns [%i] dungeons [%i] population [%i] caves [%i]", zox_tst_rg_counter_start, zox_tst_rg_tags_start,
        zox_tst_rg_frames, gone[0], gone[1], gone[2], gone[3], gone[4]);
    zox_log("[tst] [metric] region_generate mountains [%i] (at the first town [%i]) towns [%i] dungeons [%i] "
        "population map [%i]", mountains_count, zox_tst_rg_mountains_at_town, towns_count, dungeons_count, population);
    // every module's work
    zox_tst_check(zox_tst_rg_counter_start == zox_tst_rg_tags, "its counter began at [%i], not a count a module [%i]",
        zox_tst_rg_counter_start, zox_tst_rg_tags);
    zox_tst_check(zox_tst_rg_tags_start == zox_tst_rg_tags, "[%i] of [%i] modules added their work",
        zox_tst_rg_tags_start, zox_tst_rg_tags);
    for (byte i = 0; i < zox_tst_rg_tags; i++) {
        zox_tst_check(gone[i], "[%s]'s work never ended", zox_get_name(zox_tst_rg_tag(i)));
    }
    zox_tst_check(mountains_count && towns_count && population, "a module made nothing: mountains [%i] towns [%i] "
        "population map [%i]", mountains_count, towns_count, population);
    // its end
    zox_tst_check(!zox_getv(region, GenerateCounter), "its counter ended at [%i], not 0", zox_getv(region, GenerateCounter));
    zox_tst_check(!zox_has(region, Generating), "still Generating after [%i] frames", zox_tst_rg_frames);
    // towns after mountains
    zox_tst_check(gone[1] > gone[0], "its towns' work ended at frame [%i], not after its mountains' [%i]", gone[1], gone[0]);
    zox_tst_check(zox_tst_rg_mountains_at_town == (int) mountains_count,
        "its first town came with [%i] of its [%i] mountains", zox_tst_rg_mountains_at_town, mountains_count);
    int over = 0;
    for (uint i = 0; i < towns_count; i++) {
        const int2 center = zox_getv(towns[i], BlockPosition2);
        const byte2 size = zox_getv(towns[i], TownSize);
        for (uint j = 0; j < mountains_count; j++) {
            const int2 m = zox_getv(mountains[j], BlockPosition2);
            const int r = zox_getv(mountains[j], Radius);
            // the rect's nearest point to the circle's middle
            const int dx = m.x - int_max(center.x - size.x / 2, int_min(m.x, center.x + size.x / 2));
            const int dy = m.y - int_max(center.y - size.y / 2, int_min(m.y, center.y + size.y / 2));
            over += dx * dx + dy * dy < r * r;
        }
    }
    zox_tst_check(!over, "[%i] towns over a mountain", over);
    zox_tst_check(gone[2] >= gone[1] && gone[3] >= gone[1], "dungeons [%i] or population [%i] ended before the towns [%i]",
        gone[2], gone[3], gone[1]);
    for (byte i = 0; i < 4; i++) {
        zox_tst_check(gone[4] > gone[i], "caves ended at frame [%i], not after [%s] at [%i]", gone[4],
            zox_get_name(zox_tst_rg_tag(i)), gone[i]);
    }
}

void zox_tsts_region_generate(ecs* world) {
    zox_tst_add("region_generate", zox_tst_region_generate_ready, zox_tst_region_generate_check, 60);
    zox_tst_set_setup("region_generate", NULL, 1);
}
