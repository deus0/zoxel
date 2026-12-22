// Maps dump (--maps): the maps of 3 x 3 regions as images, to see what world generation made (bsh/tools/maps.sh)
//  - a realm and terrain of its own from the menus (no game, no player), a stream point in the middle of region 0, 0,
//    streamed far enough to reach the regions round it (a circle: --far 68 reaches their corners)
//  - tunks only: their maps generate, no chunks (zox_terrain_no_chunks); --maps-chunks streams chunks too, for the
//    top blocks map
//  - its seed: --maps-seed <n>, else 666: the same seed draws the same maps
//  - waits for the area's tunks (and chunks), its regions to place their towns and the towns their roads, then writes
//    <out>/<map>.bmp (--maps-out <folder>, else maps), a pixel a block, x right and z down from the regions' low
//    corner, and quits; a tunk at a lod fills its cells' blocks (lod.bmp shows which):
//      height: the ground, dark low to light high, water blue over it
//      biome: a colour a biome; vegetation: dirt, grass, weeds, trees, flowers
//      town: its map (walls, gates, homes, roads, street lamps, highways); blocks: each column's top block's colour
//      lod: each tunk's lod, dark coarse to light full; overview: heights with towns and highways over them, region
//        borders white
//  - --maps-regions <n>: the regions far round it instead, no tunks: maps_regions.c
//  - --maps-slice <x,z,x,z>: a line through the land from the side: maps_slice.c
//  - --maps-view <x,z,yaw,above;..>: pictures of the land as a camera sees it: maps_view.c
//  - --maps-full: every tunk at full detail; what the regions planned beside them, as tables and plan.bmp: maps_plan.c
#define maps_dump_wait 600.0
#define maps_dump_count 7
byte maps_dump = 0;
byte maps_dump_chunks = 0;
byte maps_dump_stage = 0;
entity maps_dump_realm = 0;
entity maps_dump_terrain = 0;
double maps_dump_time = 0;
int maps_dump_frames = 0;

// counts the area's tunks done (and their chunks with --maps-chunks), 1 once they, its regions and towns are
static inline byte maps_dump_ready(ecs* world, entity terrain, int* done, int* total) {
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int rb = maps_dump_region_blocks(world, terrain);
    const TunkLinks* tunks = zox_get(terrain, TunkLinks);
    *done = 0;
    *total = 0;
    for (int z = -rb; z < rb * 2; z += length)
    for (int x = -rb; x < rb * 2; x += length) {
        const entity tunk = int2_hashmap_get(tunks->value, (int2) { floor_div(x, length), floor_div(z, length) });
        (*total)++;
        *done += zox_valid(tunk) && !zox_has(tunk, Generating) && (!maps_dump_chunks || tunk_map_colors(world, tunk));
    }
    const RegionLinks* regions = zox_get(terrain, RegionLinks);
    for (int y = -1; y <= 1; y++)
    for (int x = -1; x <= 1; x++) {
        const entity region = int2_hashmap_get(regions->value, (int2) { x, y });
        if (!zox_valid(region) || !maps_dump_region_done(world, region)) {
            return 0;
        }
    }
    return *done == *total;
}

// the ground's colour: dark low to light high, blue under the sea
void maps_dump_write(ecs* world, entity terrain) {
    const char* maps_dump_names[maps_dump_count] = { "height", "biome", "vegetation", "town", "blocks", "lod", "overview" };
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int rb = maps_dump_region_blocks(world, terrain);
    const int side = rb * maps_dump_regions;
    const int sea = terrain_sea_height * render_distance_y;
    const int max_height = int_min(render_distance_y * (length - 1), 255);
    byte* images[maps_dump_count];
    for (byte m = 0; m < maps_dump_count; m++) {
        images[m] = calloc((size_t) side * side * 3, 1);
    }
    const TunkLinks* tunks = zox_get(terrain, TunkLinks);
    int drawn = 0, missing = 0;
    for (int tz = 0; tz < side / length; tz++)
    for (int tx = 0; tx < side / length; tx++) {
        const entity tunk = int2_hashmap_get(tunks->value, (int2) { floor_div(-rb, length) + tx, floor_div(-rb, length) + tz });
        if (!zox_valid(tunk) || zox_has(tunk, Generating)) {
            missing++;
            continue;
        }
        drawn++;
        const byte lod = zox_getv(tunk, TunkLod);
        const int cells = octree_size(lod), cell_blocks = length / cells;
        const HeightMap* heights = zox_get(tunk, HeightMap);
        const BiomeMap* biomes = zox_get(tunk, BiomeMap);
        const VegetationMap* vegetation = zox_get(tunk, VegetationMap);
        const TownMap* towns = zox_get(tunk, TownMap);
        const byte lod_v = (byte) int_clamp(30 + lod * 225 / int_max(zox_getv(terrain, NodeDepth), 1), 0, 255);
        for (int my = 0; my < cells; my++)
        for (int mx = 0; mx < cells; mx++) {
            const byte2 column = { mx, my };
            const int height = getv_HeightMap(heights, lod, column);
            const byte biome = getv_BiomeMap(biomes, lod, column);
            const byte plant = made_VegetationMap(vegetation, lod) ? getv_VegetationMap(vegetation, lod, column) : 255;
            const byte town = getv_TownMap(towns, lod, column);
            const color height_color = maps_dump_height_color(height, sea, max_height);
            const color biome_color = maps_dump_biome_color(biome);
            const color plant_color = maps_key_color(maps_vegetation_keys, maps_keys_count(maps_vegetation_keys), plant);
            const color town_color = maps_key_color(maps_town_keys, maps_keys_count(maps_town_keys), town);
            for (int by = 0; by < cell_blocks; by++)
            for (int bx = 0; bx < cell_blocks; bx++) {
                const int px = tx * length + mx * cell_blocks + bx, py = tz * length + my * cell_blocks + by;
                maps_dump_set(images[0], side, px, py, height_color);
                maps_dump_set(images[1], side, px, py, biome_color);
                maps_dump_set(images[2], side, px, py, plant_color);
                maps_dump_set(images[3], side, px, py, town_color);
                maps_dump_set(images[5], side, px, py, (color) { lod_v, lod_v, lod_v, 255 });
                maps_dump_set(images[6], side, px, py, town ? town_color : height_color);
            }
        }
        // its top blocks, at its chunks' detail (--maps-chunks)
        const TunkMapColors* colors = maps_dump_chunks ? zox_get(tunk, TunkMapColors) : NULL;
        const int colors_side = colors && colors->length ? (int) roundf(sqrtf(colors->length)) : 0;
        for (int cy = 0; cy < colors_side; cy++)
        for (int cx = 0; cx < colors_side; cx++) {
            const int each = length / colors_side;
            for (int by = 0; by < each; by++)
            for (int bx = 0; bx < each; bx++) {
                maps_dump_set(images[4], side, tx * length + cx * each + bx, tz * length + cy * each + by,
                    colors->value[cx + cy * colors_side]);
            }
        }
    }
    // region borders on the overview
    for (int k = 0; k <= maps_dump_regions; k++) {
        for (int i = 0; i < side; i++) {
            maps_dump_set(images[6], side, k * rb, i, color_white);
            maps_dump_set(images[6], side, i, k * rb, color_white);
        }
    }
    zox_mkdirs(maps_dump_out);
    maps_legend_write(world, terrain, 1, -rb, max_height);
    for (byte m = 0; m < maps_dump_count; m++) {
        if (m != 4 || maps_dump_chunks) {
            maps_dump_save(maps_dump_names[m], images[m], side);
        }
    }
    maps_plan_write(world, terrain, images[0], side);     // over the heights, saved by now
    for (byte m = 0; m < maps_dump_count; m++) {
        free(images[m]);
    }
    zox_log("[maps] [%i x %i] blocks from [%i %i], seed [%li], [%i] tunks drawn, [%i] missing, in [%s]",
        side, side, -rb, -rb, (long) maps_dump_seed, drawn, missing, maps_dump_out);
}

void maps_dump_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    const double now = get_time_ms() / 1000.0;
    maps_dump_frames++;
    if (maps_dump_stage == 0) {
        // a realm of its own, once the menus are up
        if (!zox_valid(local_game) || !zox_valid(main_app) || maps_dump_frames < 5) {
            return;
        }
        maps_dump_realm = spawn_realm(world, local_game, maps_dump_seed);
        realm_generate_start(world, maps_dump_realm);
        maps_dump_stage = 1;
        return;
    }
    if (maps_dump_stage == 1) {
        if (realm_generating(world, maps_dump_realm)) {
            return;
        }
        maps_dump_terrain = spawn_terrain(world, maps_dump_realm, zox_getv(maps_dump_realm, Seed));
        maps_dump_stage = 2;
        return;
    }
    const entity terrain = maps_dump_terrain;
    if (maps_dump_stage == 2) {
        maps_dump_time = now;
        maps_dump_stage = 3;
        if (maps_views[0]) {
            return;     // its cameras stream
        }
        if (maps_slice) {
            maps_slice_stream(world, terrain);
            return;
        }
        // a stream point in the middle of region 0, 0
        const float scale = zox_getv(terrain, BlockScale);
        const float middle = maps_dump_region_blocks(world, terrain) * 0.5f * scale;
        const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * scale;
        const entity streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { middle, chunk, middle });
        zox_setv(streamer, StreamerLevel, maps_regions ? stream_level_region : stream_level_tunk);
        if (maps_regions) {
            return;
        }
        zox_log("[maps] seed [%li]: streaming 3 x 3 regions round [%.0f %.0f]%s", (long) maps_dump_seed,
            middle / scale, middle / scale, maps_dump_chunks ? " with chunks" : "");
        return;
    }
    if (maps_views[0]) {
        if (maps_view_step(world, terrain) || now - maps_dump_time > maps_dump_wait) {
            engine_end();
        }
        return;
    }
    // a look every 30 frames (a walk over ~9000 tunks)
    if (maps_dump_frames % 30) {
        return;
    }
    int done, total;
    const byte ready = maps_slice ? maps_slice_ready(world, terrain, &done, &total) :
        maps_regions ? maps_regions_ready(world, terrain, &done, &total) :
        maps_dump_ready(world, terrain, &done, &total);
    if (maps_dump_frames % 300 == 0) {
        zox_log("[maps] [%i of %i] %s done after [%.0fs]", done, total, maps_slice ? "columns" : maps_regions ? "regions" : "tunks",
            now - maps_dump_time);
    }
    if (!ready && now - maps_dump_time < maps_dump_wait) {
        return;
    }
    if (!ready) {
        zox_logw("[maps] still generating after [%.0fs] ([%i of %i]), drawing what's there", now - maps_dump_time, done, total);
    }
    if (maps_slice) {
        maps_slice_write(world, terrain);
    } else if (maps_regions) {
        zox_log("[maps] [%i] regions ready after [%.1fs]", done, now - maps_dump_time);
        maps_regions_write(world, terrain);
    } else {
        maps_dump_write(world, terrain);
    }
    maps_cost_write(world, terrain);
    engine_end();
    zox_sys_on_end();
} zoxd_system(maps_dump_system);

void process_arguments_maps_dump(ecs* world, char* args[], int count) {
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--maps") == 0) {
            maps_dump = 1;
        } else if (strcmp(args[i], "--maps-chunks") == 0) {
            maps_dump = 1;
            maps_dump_chunks = 1;
        } else if (strcmp(args[i], "--maps-full") == 0) {
            disable_terrain_lods = 1;
        } else if (strcmp(args[i], "--maps-regions") == 0 && i + 1 < count) {
            maps_dump = 1;
            maps_regions = int_clamp(atoi(args[++i]), 1, 20);
            region_far = maps_regions;
        } else if (strcmp(args[i], "--maps-slice") == 0 && i + 1 < count) {
            if (sscanf(args[++i], "%d,%d,%d,%d", &maps_slice_line.x, &maps_slice_line.y, &maps_slice_line.z, &maps_slice_line.w) != 4) {
                zox_loge("[maps] --maps-slice takes x,z,x,z");
                continue;
            }
            maps_dump = maps_dump_chunks = maps_slice = 1;
            disable_terrain_lods = 1;
        } else if (strcmp(args[i], "--maps-view") == 0 && i + 1 < count) {
            snprintf(maps_views, sizeof(maps_views), "%s", args[++i]);
            maps_dump = maps_dump_chunks = 1;
        } else if (strcmp(args[i], "--maps-seed") == 0 && i + 1 < count) {
            maps_dump_seed = atol(args[++i]);
        } else if (strcmp(args[i], "--maps-out") == 0 && i + 1 < count) {
            snprintf(maps_dump_out, sizeof(maps_dump_out), "%s", args[++i]);
        }
    }
    if (maps_dump) {
        zox_terrain_no_chunks = !maps_dump_chunks;
        zox_enable(zox_id(maps_dump_system));
    }
}
