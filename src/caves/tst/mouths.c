// tst: cave_mouths, some worms reach the surface, on dry ground, and nothing else opens it (regions.c)
//  - every region has a mouth; each one's ground at its start is open and dry
//  - past its mouth, and all along the other worms, every column over a segment has ground over the tunnel's top: so no
//    sea or lake floor is opened (the land's height is their floor)
//  - the antithesis: the mouths' own open parts do break the ground, by the same count
//  - run: bash bsh/tst.sh cave_mouths
// the columns over a segment where the tunnel reaches the ground's top block
static int zox_tst_cave_breaks(const TerrainHeights* th, const CaveSegment* s) {
    const float3 low = cave_segment_low(s), high = cave_segment_high(s);
    int breaks = 0;
    for (int x = floorf(low.x); x <= high.x; x++) for (int z = floorf(low.z); z <= high.z; z++) {
        const int ground = terrain_height_at(th, (int2) { x, z });
        breaks += ground <= high.y && cave_segment_holds(s, (float3) { x + 0.5f, ground + 0.5f, z + 0.5f });
    }
    return breaks;
}

static void zox_tst_cave_mouths_check(ecs* world) {
    TerrainHeights th;
    if (!terrain_heights_begin(world, zox_tst_world_terrain, &th)) {
        zox_tst_check(0, "the terrain has no heights");
        return;
    }
    const int sea = terrain_sea_height * render_distance_y;
    int mouths = 0, without = 0, closed = 0, wet = 0, breaks = 0, mouth_breaks = 0, tops = 0;
    for (byte r = 0; r < zox_tst_cave_regions_count - 1; r++) {
        entity worms[zox_children_capacity];
        const uint count = zox_tst_cave_region_worms(world, zox_tst_cave_regions[r], worms);
        int found = 0;
        for (uint i = 0; i < count; i++) {
            const CaveSegments* s = zox_get(worms[i], CaveSegments);
            const byte mouth = zox_has(worms[i], CaveMouth);
            const float3 from = s->value[0].start;
            if (mouth) {
                found++;
                const int2 column = { (int) floorf(from.x), (int) floorf(from.z) };
                const int ground = terrain_height_at(&th, column);
                closed += !zox_tst_cave_open(world, (int3) { column.x, ground, column.y }, zox_tst_cave_regions_count - 1);
                wet += terrain_rect_wet_share(&th, column, byte2_single(cave_mouth_size), sea) > 0;
            }
            for (int j = 0; j < s->length; j++) {
                const float3 end = s->value[j].end;
                const byte open = mouth && float2_distance((float2) { from.x, from.z }, (float2) { end.x, end.z }) < cave_mouth_length + cave_step;
                const int broken = zox_tst_cave_breaks(&th, &s->value[j]);
                *(open ? &mouth_breaks : &breaks) += broken;
                tops += !open && end.y > 0;
            }
        }
        without += !found;
        mouths += found;
    }
    zox_log("[tst] [metric] cave_mouths [%i] mouths, [%i] columns open at them, [%i] elsewhere, [%i] segments over height 0", mouths,
        mouth_breaks, breaks, tops);
    zox_tst_check(mouths && !without, "[%i] mouths, [%i] regions without one", mouths, without);
    zox_tst_check(!closed, "[%i] mouths' ground isn't open", closed);
    zox_tst_check(!wet, "[%i] mouths by water", wet);
    zox_tst_check(!breaks, "[%i] columns open to the ground away from a mouth", breaks);
    zox_tst_check(mouth_breaks, "the mouths don't break the ground either");
}
