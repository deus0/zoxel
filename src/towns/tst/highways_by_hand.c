// tst: highway_links, highways between towns made by hand (src/towns/fun/highways.c)
//  - the same terrain a tunk's test uses (world_only.c), the 3x3 regions round region 0 0 in its RegionLinks,
//    none generating, then two towns by hand as the region's children, 300 blocks apart
//  - checks: the box round them has a link, the same asked twice, and each of its ends in one of the box's halves
//  - run: bash bsh/tst.sh highway_links
#define zox_tst_hbh_seed 4242
static entity zox_tst_hbh_terrain = 0;
static entity zox_tst_hbh_a = 0;
static entity zox_tst_hbh_b = 0;

static byte zox_tst_highway_links_ready(ecs* world) {
    if (!zox_tst_hbh_terrain) {
        zox_tst_hbh_terrain = zox_tst_world_ready(world);
        if (!zox_tst_hbh_terrain) {
            return 0;
        }
        const entity region = zox_tst_regions(world, zox_tst_hbh_terrain, int2_zero, zox_tst_hbh_seed);
        zox_tst_hbh_a = spawn_town(world, prefab_town, region, zox_tst_hbh_seed, (int2) { 8, 8 }, (byte2) { 12, 12 }, 4, 1);
        zox_setv(zox_tst_hbh_a, GenerateTown, 0);
        zox_tst_hbh_b = spawn_town(world, prefab_town, region, zox_tst_hbh_seed, (int2) { 308, 8 }, (byte2) { 12, 12 }, 4, 1);
        zox_setv(zox_tst_hbh_b, GenerateTown, 0);
        return 0;
    }
    return zox_valid(zox_tst_hbh_a) && zox_valid(zox_tst_hbh_b);
}

void zox_tst_highway_links_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_hbh_a) && zox_valid(zox_tst_hbh_b), "the two towns aren't there");
    if (!zox_valid(zox_tst_hbh_a) || !zox_valid(zox_tst_hbh_b)) {
        return;
    }
    Highways highways;
    highways_begin(&highways, world, zox_tst_hbh_terrain, int2_zero);
    int2 ends[highway_ends_max_tunk];
    const int count = highways_in_box(&highways, (int2) { 0, 0 }, (int2) { 512, 512 }, ends, highway_ends_max_tunk);
    zox_tst_check(count > 0, "the whole box gave [%i] link ends", count);
    int2 ends2[highway_ends_max_tunk];
    const int count2 = highways_in_box(&highways, (int2) { 0, 0 }, (int2) { 512, 512 }, ends2, highway_ends_max_tunk);
    byte same = count == count2;
    for (int i = 0; same && i < count; i++) {
        same = ends[i].x == ends2[i].x && ends[i].y == ends2[i].y;
    }
    zox_tst_check(same, "asked twice, the ends differ");
    // the two halves of the box: every whole-box end is in one of them (a link crossing the split is in both)
    int2 ends_l[highway_ends_max_tunk];
    const int count_l = highways_in_box(&highways, (int2) { 0, 0 }, (int2) { 256, 512 }, ends_l, highway_ends_max_tunk);
    int2 ends_r[highway_ends_max_tunk];
    const int count_r = highways_in_box(&highways, (int2) { 256, 0 }, (int2) { 512, 512 }, ends_r, highway_ends_max_tunk);
    byte covered = 1;
    for (int i = 0; covered && i < count; i++) {
        byte in_l = 0;
        for (int j = 0; j < count_l; j++) {
            in_l |= ends_l[j].x == ends[i].x && ends_l[j].y == ends[i].y;
        }
        byte in_r = 0;
        for (int j = 0; j < count_r; j++) {
            in_r |= ends_r[j].x == ends[i].x && ends_r[j].y == ends[i].y;
        }
        covered = in_l | in_r;
    }
    zox_tst_check(covered, "an end of the whole box is in neither half");
}

void zox_tsts_highways_by_hand(ecs* world) {
    zox_tst_add("highway_links", zox_tst_highway_links_ready, zox_tst_highway_links_check, 30);
    zox_tst_set_setup("highway_links", NULL, 1);
}
