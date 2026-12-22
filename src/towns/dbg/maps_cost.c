// What each step of generation cost, cost.tsv: its system's spans (profile/mcr/spans.c) summed since the game began, cpu
//  time over every thread, with how many of its kind there are at each lod (tunks by their maps', chunks by their blocks')
//  - a step's time isn't split by lod: a span doesn't say which tunk or chunk its runs took
//  - --profile takes the spans each frame, so none are written with it
typedef struct {
    const char* name;
    const char* kind;
    const char* system;
} MapsStep;

#ifdef zox_tests

// by name: its module may use this one (dungeons)
static int maps_cost_system(ecs* world, const char* name) {
    for (int i = 0; i < zox_systems_count; i++) {
        const char* named = zox_get_name(zox_systems[i]);
        if (named && !strcmp(named, name)) {
            return i;
        }
    }
    zox_logw("[maps] no system [%s], its step has no cost", name);
    return -1;
}

void maps_cost_write(ecs* world, entity terrain) {
    const MapsStep steps[] = {
        { "mountains", "regions", "region_mountain_system" },
        { "towns", "regions", "region_towns_system" },
        { "caves", "regions", "caves_spawn_system" },
        { "dungeons", "regions", "dungeons_spawn_system" },
        { "biomes", "tunks", "biome_map_system" },
        { "heights", "tunks", "height_map_system" },
        { "vegetation", "tunks", "vegetation_map_system" },
        { "mountains", "tunks", "mountain_map_system" },
        { "towns", "tunks", "town_map_system" },
        { "landfill", "chunks", "landfill_chunk_system" },
        { "caves", "chunks", "cave_chunk_system" },
        { "vegetation", "chunks", "vegetation_chunk3_system" },
        { "towns", "chunks", "town_walls_system" },
        { "dungeons", "chunks", "dungeon_chunk_system" },
    };
    FILE* file = zox_profile_spikes ? NULL : maps_plan_table("cost", "kind\tstep\tms\truns\trows");
    if (file) {
        for (uint i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
            const int index = maps_cost_system(world, steps[i].system);
            if (index >= 0 && zox_system_spans[index].runs) {
                const zox_system_span* span = &zox_system_spans[index];
                fprintf(file, "%s\t%s\t%.3f\t%u\t%u\n", steps[i].kind, steps[i].name, span->total / 1000.0, span->runs, span->rows);
            }
        }
        fclose(file);
    }
    const char* kinds[] = { "regions", "tunks", "chunks" };
    int counts[3][256] = { 0 };
    iter it = zox_children(world, terrain);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, Generating)) {
                continue;
            }
            if (zox_has(e, Region)) {
                counts[0][0]++;
            } else if (zox_has(e, Tunk)) {
                counts[1][zox_getv(e, TunkLod)]++;
            } else if (zox_has(e, TerrainChunk)) {
                counts[2][zox_getv(e, NodeDepth)]++;
            }
        }
    }
    file = maps_plan_table("made", "kind\tlod\tcount");
    for (int k = 0; file && k < 3; k++) {
        for (int lod = 0; lod < 256; lod++) {
            if (counts[k][lod]) {
                fprintf(file, "%s\t%i\t%i\n", kinds[k], lod, counts[k][lod]);
            }
        }
    }
    if (file) {
        fclose(file);
    }
}

#else

// no spans in release builds
void maps_cost_write(ecs* world, entity terrain) {
    (void) world;
    (void) terrain;
}

#endif
