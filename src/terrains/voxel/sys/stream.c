// TODO Mark neighbors of spawning chunks as Dirty (NeighborsDirty)

// every terrain's streamers: room for any one's points
static inline int terrain_streamers_count(ecs* world, query* query) {
    int count = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        count += it2.count;
    }
    return int_min(count, 255);
}

// chunk columns a streamer streams round it
static inline byte terrain_streamer_far(ecs* world, entity e) {
    const byte own = zox_has(e, StreamerFar) ? zox_getv(e, StreamerFar) : 0;
    return own && own < terrain_lod_far ? own : terrain_lod_far;
}

// the chunk columns of a terrain's streamers at a level or over (a StreamerLevel, streaming/com/queue.c), and how far each
//  streams
static inline byte terrain_stream_points(ecs* world, query* query, entity terrain, byte level_least, int2* points, byte* fars, int most) {
    byte count = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(StreamerLevel);
        zox_sys_in_2(StreamPosition);
        for (int j = 0; j < it2.count; j++) {
            zox_sys_i_2(StreamerLevel, level);
            zox_sys_i_2(StreamPosition, point);
            if (level->value >= level_least && count < most &&
                zox_get_link(world, it2.entities[j], StreamLink) == terrain) {
                fars[count] = terrain_streamer_far(world, it2.entities[j]);
                points[count++] = (int2) { point->value.x, point->value.z };
            }
        }
    }
    zox_sys_query_end();
    return count;
}

// a column's distance to its closest streamer that reaches it (local coop: one streamer set the columns round it to its own distance
//  while another was closer, so their lods fought each time either moved, tst coop_streamers)
static inline int terrain_stream_distance(int2 position, int distance, const int2* points, const byte* fars, byte count) {
    for (byte k = 0; k < count; k++) {
        const int other = int2_distance(points[k], position);
        if (other < distance && other <= fars[k]) {
            distance = other;
        }
    }
    return distance;
}

// The incoming sweep only visits the new window. Queue columns that fell outside every loading streamer's range.
static void terrain_stream_queue_departures(ecs* world, const int2_hashmap* tunks, TerrainSpawnQueue* queue,
    const int2* points, const byte* fars, byte count, int size)
{
    const int outside = size + 1;
    for (size_t i = 0; i < queue->count; i++) {
        TerrainSpawnUpdate* update = &queue->ptr[i];
        if (update->level == stream_level_tunk) {
            update->distance = terrain_stream_distance(update->position, outside, points, fars, count);
        }
    }
    for (uint bucket = 0; bucket < tunks->size; bucket++) {
        for (const int2_hashmap_pair* pair = tunks->data[bucket]; pair; pair = pair->next) {
            const entity tunk = pair->value;
            const int2 position = zox_getv(tunk, TunkPosition);
            if (!zox_has(tunk, TunkUnloading) && terrain_stream_distance(position, outside, points, fars, count) == outside) {
                add_or_set_TerrainSpawnQueue(queue, (TerrainSpawnUpdate) {
                    .position = position,
                    .distance = outside,
                    .tunk = tunk,
                    .level = stream_level_tunk,
                    .time = zox_current_time,
                });
            }
        }
    }
}

// the row offset (z) of a sweep's row r: the centre first, then out each side (0, -1, 1, -2, 2 ..)
static inline int terrain_stream_row_offset(int r) {
    return r == 0 ? 0 : (r & 1 ? -(r + 1) / 2 : r / 2);
}

#define zox_terrain_stream_budget_ms 1.0   // queueing a sweep's rows, a frame (a terrain)

// NOTE: Queues every column round a streamer that moved (StreamDirty) to spawn or update, spread over frames: rows of
//  columns, the centre ones first, within a budget a frame (StreamRow: the next row, -1 none; StreamSwept: from where)
//  - a sweep at far 32 is 65 x 65 columns (~6.6ms at once); it ran whole on all 3 frames of StreamDirty (trigger,
//    active, end), now once a move, a little a frame; always one row even when the query alone exceeds the budget
void terrain_stream_system(iter* it) {
    byte dbg_log = 0;
    const int size = terrain_lod_far;
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TunkLinks);
    zox_sys_in(RegionLinks);
    zox_sys_in(ContinentLinks);
    zox_sys_out(TerrainSpawnQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TunkLinks, tunks);
        zox_sys_i(RegionLinks, regions);
        zox_sys_i(ContinentLinks, continents);
        zox_sys_o(TerrainSpawnQueue, queue);
        const int streamers = terrain_streamers_count(world, query);
        int2 points[streamers + 1], region_points[streamers + 1];
        byte fars[streamers + 1], region_fars[streamers + 1];
        const byte points_count = terrain_stream_points(world, query, e, stream_level_tunk, points, fars, streamers);
        const byte region_points_count = terrain_stream_points(world, query, e, stream_level_region, region_points, region_fars, streamers);
        byte queued_departures = 0, queued_regions = 0;
        const double budget_start = get_time_ms();
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(StreamerLevel);
            zox_sys_in_2(StreamPosition);
            zox_sys_out_2(StreamRow);
            zox_sys_out_2(StreamSwept);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_i_2(StreamerLevel, level);
                zox_sys_i_2(StreamPosition, stream_position);
                zox_sys_o_2(StreamRow, row);
                zox_sys_o_2(StreamSwept, swept);
                if (zox_get_link(world, it2.entities[j], StreamLink) != e) {
                    continue;
                }
                // a sweep from where it is: when it's moved since its last (StreamSwept), or restreamed (its StreamSwept
                //  none: a game start, a town placed); waiting on one StreamDirty frame missed some (two_streamers)
                if (!int3_equals(swept->value, stream_position->value)) {
                    if (level->value >= stream_level_tunk && !queued_departures) {
                        terrain_stream_queue_departures(world, tunks->value, queue, points, fars, points_count, size);
                        queued_departures = 1;
                    }
                    if (!queued_regions) {
                        stream_queue_areas(world, continents->value, queue, stream_level_continent, region_points, region_points_count);
                        stream_queue_areas(world, regions->value, queue, stream_level_region, region_points, region_points_count);
                        queued_regions = 1;
                    }
                    swept->value = stream_position->value;
                    row->value = level->value >= stream_level_tunk ? 0 : -1;
                }
                if (row->value < 0) {
                    continue;
                }
                const int2 stream_position2 = (int2) { stream_position->value.x, stream_position->value.z };
                const int reach = terrain_streamer_far(world, it2.entities[j]), rows = reach * 2 + 1;
                byte row_done = 0;
                while (row->value < rows && (!row_done || get_time_ms() - budget_start < zox_terrain_stream_budget_ms)) {
                    const int z = stream_position2.y + terrain_stream_row_offset(row->value);
                    for (int x = stream_position2.x - reach; x <= stream_position2.x + reach; x++) {
                        const int2 tunk_position = (int2) { x, z };
                        const entity tunk = int2_hashmap_get(tunks->value, tunk_position);
                        // NOTE: If tunk doesnt exist, spawn new terrain pillar here!
                        const byte added = add_or_set_TerrainSpawnQueue(queue, (TerrainSpawnUpdate) {
                            .tunk = tunk,
                            .level = stream_level_tunk,
                            .position = tunk_position,
                            .distance = terrain_stream_distance(tunk_position, size + 1, points, fars, points_count),
                            .time = zox_current_time,
                        });
                        if (dbg_log && added) {
                            zox_log("Queueing Update: Tunk [%s] At [%ix%i]", zox_getn(tunk), x, z);
                        }
                    }
                    row->value++;
                    row_done = 1;
                }
                if (row->value >= rows) {
                    row->value = -1;
                }
            }
        }
        zox_sys_query_end();
    }
    zox_sys_on_end();
} zoxd_system(terrain_stream_system);

// sets a tunk's new distance on it and its chunks; a new lod also sets their depth and starts the chunks' lod swaps
//  returns 0 if the distance is the same, 1 for only the distance, 2 if its lod changed
static inline byte stream_tunk_distance(ecs* world, entity terrain, entity tunk, const Chunk3Stack* stack, byte new_distance) {
    byte dbg_log = 0;
    if (zox_has(tunk, TunkUnloading)) {
        zox_remove(tunk, TunkUnloading);
    }
    RenderDistance* tunk_distance = zox_getm(tunk, RenderDistance);
    // its land simulated at a lod, its chunks drawn at the depth that lod has
    const byte new_simulation = camera_distance_to_simulation_lod(new_distance);
    const byte new_depth = terrain_depth - new_simulation;
    SimulationLod* simulation = zox_getm(tunk, SimulationLod);
    const byte distance_dirty = tunk_distance->value != new_distance;
    const byte lod_dirty = simulation->value != new_simulation;
    if (!distance_dirty && !lod_dirty) {
        return 0;
    }
    tunk_distance->value = new_distance;
    if (lod_dirty) {
        simulation->value = new_simulation;
    }
    TunkLod* lod = zox_getm(tunk, TunkLod);
    // a lod raised while its maps generate is held (TunkLodPending, its SimulationLod): it starts again once they're
    //  done (tunks/sys/stack_trigger.c)
    if (new_depth > lod->value && zox_has(tunk, Generating)) {
        zox_add(tunk, TunkLodPending);
    } else if (new_depth > lod->value) {
        lod->value = new_depth;
        zox_add(tunk, Generating);
        if (dbg_log) {
            zox_log("Tunk Depth [%s] Dist [%i] Depth [%i]",
                zox_getn(tunk),
                new_distance,
                lod->value);
        }
    }
    for (int stack_i = 0; stack_i < stack->length; stack_i++) {
        const int y = stack_i - stack->length / 2;
        entity chunk = stack->value[stack_i];
#ifdef zox_safety_checks
        if (!zox_valid(chunk)) {
            zox_logw("[%s]'s Chunk missing at Y [%i]",
                zox_getn(tunk),
                y);
            continue;
        }
#endif
        zox_setm(chunk, RenderDistance, new_distance);
        zox_modified(chunk, RenderDistance);    // observers: its entities, bodies and vodes
        if (!lod_dirty) {
            continue;
        }
        zox_setm(chunk, RenderDepth, new_depth);
        // legacy swaps: unsettled now, its neighbours open their faces into it till it's swapped (chunk_side_depth)
        //  - atomic swaps skip it: a shown neighbour mesh rebuilt now read the depth this chunk still shows
        //    (chunk_border_depth), the same faces, and the swap's group prepares the replacements itself; it was ~2000
        //    BuildMesh adds in a crossing's frame (8 lod updates x a stack x 6 neighbours' meshes, doc/engine/experiments.md)
        if (!zox_chunks3_atomic_transitions || zox_terrain_lod_start_rebuild) {
            chunk_neighbors_rebuild_sides(world, chunk);
        }
        // NOTE: New component
        zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_start);
        if (dbg_log >= 2) {
            zox_log("   + Chunk [%s] Depth[%i]",
                zox_getn(chunk),
                new_depth);
        }

    }
    return lod_dirty ? 2 : 1;
}

// distance only updates (the lod stays) are cheap: applied to every queued tunk at once, outside the budget, so the
//  budget goes to lod changes and spawns (most of a crossing's updates were distance only), doc/features/streaming.md
static inline void stream_queue_distances(ecs* world, entity terrain, TerrainSpawnQueue* queue) {
    for (size_t i = 0; i < queue->count;) {
        const TerrainSpawnUpdate* update = &queue->ptr[i];
        const byte distance = update->distance;
        const entity tunk = update->tunk;
        if (!tunk || distance > terrain_lod_far || !zox_valid(tunk) ||
            camera_distance_to_simulation_lod(distance) != zox_getv(tunk, SimulationLod))
        {
            i++;
            continue;
        }
        remove_at_TerrainSpawnQueue(queue, i);
        if (stream_tunk_distance(world, terrain, tunk, zox_get(tunk, Chunk3Stack), distance)) {
            stream_slots_distance++;
        }
    }
}

void terrain_stream_queue_system(iter* it) {
    byte dbg_log = 0;
    // a time budget a frame, so a fast machine streams faster and a slow frame doesn't spike; capped in count too,
    //  since what it starts costs more later. Always attempt one update, even if getting to the loop spent the budget.
    const uint max_process = stream_updates_max_per_frame;
    const double budget_start = get_time_ms();
    int3 size = (int3) {
        terrain_lod_far,
        render_distance_y,
        terrain_lod_far
    };
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(BlockScale);
    zox_sys_in(NodeDepth);
    zox_sys_out(TerrainSpawnQueue);
    zox_sys_out(ContinentLinks);
    zox_sys_out(RegionLinks);
    zox_sys_out(TunkLinks);
    zox_sys_out(ChunkLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockScale, block_scale);
        zox_sys_i(NodeDepth, depth);
        zox_sys_o(TerrainSpawnQueue, queue);
        zox_sys_o(ContinentLinks, continents);
        zox_sys_o(RegionLinks, regions);
        zox_sys_o(TunkLinks, tunks);
        zox_sys_o(ChunkLinks, chunks);
        if (!queue->count) {
            continue;
        }
        if (dbg_log) {
            zox_log(
                "[Stream] Terrain [%i] queue count [%i]",
                e,
                queue->count
            );
        }
        entity realm = zox_get_parent(world, e);
        entity tilemap = zox_get_link(world, e, Tilemap);
        uint processed = 0;
        byte attempted = 0;
        stream_queue_distances(world, e, queue);
        while (queue->count && processed < max_process && (!attempted || get_time_ms() - budget_start < stream_update_ms)) {
            attempted = 1;

            // TerrainSpawnUpdate update = remove_TerrainSpawnQueue(queue);
            TerrainSpawnUpdate update = remove_next_TerrainSpawnQueue(queue, zox_current_time, stream_update_aging);
            if (update.level == stream_level_region && stream_area_gone(update.distance)) {
                stream_area_unload(world, regions->value, tunks->value, stream_level_region, update.position);
                continue;
            }
            if (update.level == stream_level_continent && stream_area_gone(update.distance)) {
                stream_area_unload(world, continents->value, regions->value, stream_level_continent, update.position);
                continue;
            }
            if (update.level == stream_level_continent) {
                stream_continent(world, e, continents, seed->value, update.position, update.lod);
                continue;
            }
            if (update.level == stream_level_region) {
                stream_region(world, e, regions, continents, seed->value, depth->value, update.position, update.lod);
                continue;
            }

            byte new_distance = update.distance;
            byte is_kill = new_distance > terrain_lod_far;
            // An earlier unload can have removed a column while its next update was queued.
            const entity existing = zox_valid(update.tunk) ? update.tunk :
                int2_hashmap_get(tunks->value, update.position);
            if (zox_valid(existing)) {
                const entity tunk = existing;
                const Chunk3Stack* stack = zox_get(tunk, Chunk3Stack);
                // left: unloaded a little a frame (sys/stream_unload.c); back before it's gone: kept
                if (is_kill) {
                    if (!zox_has(tunk, TunkUnloading)) {
                        zox_add(tunk, TunkUnloading);
                        zox_getm(tunk, RenderDistance)->value = terrain_lod_far + 1;    // till it's come back to
                    }
                    continue;
                }
                const byte changed = stream_tunk_distance(world, e, tunk, stack, new_distance);
                if (!changed) {
                    continue;
                }
                if (changed == 2) {
                    stream_slots_lod++;
                } else {
                    stream_slots_distance++;
                }
                processed++;
                continue;
            }
            // TODO: Move this into queue system later
            if (is_kill) {
                continue;
            }
            // if spawn
            // its region came before it (stream_area_distance), unless the queue was cleared between (town_placer.c)
            const int2 region_position = tunk_position_to_region_position(update.position);
            entity region = int2_hashmap_get(regions->value, region_position);
            if (!zox_valid(region)) {
                region = stream_region(world, e, regions, continents, seed->value, depth->value, region_position, 0);
            }
            byte new_depth = camera_distance_to_terrain_render_depth(new_distance);
            const entity tunk = spawn_tunk(
                world,
                prefab_tunk2,
                e,
                region,
                update.position,
                new_distance,
                new_depth);
            zox_add(tunk, Generating);  // its maps: each module's observer adds its work (src/_/fun/generate.c)
            int2_hashmap_add(tunks->value, update.position, tunk);
            if (dbg_log) {
                zox_log("New Tunk: [%ix%i] dist [%i]",
                    update.position.x,
                    update.position.y,
                    update.distance);
            }
            // tunks only (towns/dbg/maps_dump.c, --maps): their maps generate, no chunks
            if (zox_terrain_no_chunks) {
                stream_slots_spawn++;
                processed++;
                continue;
            }
            // Spawn chunks per Tunk, if new!
            Chunk3Stack stack = (Chunk3Stack) { 0 };
            initialize_Chunk3Stack(&stack, size.y * 2 + 1);
            int stack_i = 0;
            for (int y = - size.y; y <= size.y; y++, stack_i++) {
                int3 chunk_position = (int3) {
                    update.position.x,
                    y,
                    update.position.y
                };
                entity chunk = spawn_chunk3_textured(
                    world,
                    prefab_chunk_terrain,
                    realm,
                    e,
                    tilemap,
                    seed->value,
                    chunk_position,
                    depth->value,
                    block_scale->value,
                    update.distance,
                    new_depth);
                zox_link(world, chunk, TunkLink, tunk);
                if (y == render_distance_y) {
                    zox_add(chunk, SunnyChunk);
                } else if (y == -render_distance_y) {
                    zox_add(chunk, BottomChunk);
                }
                int3_hashmap_add(chunks->value, chunk_position, chunk);
                stack.value[stack_i] = chunk;
                if (dbg_log) {
                    zox_log("New Chunk: [%ix%ix%i] dist [%i]",
                        chunk_position.x, chunk_position.y, chunk_position.z, update.distance);
                }
            }
            zox_set_ptr(tunk, Chunk3Stack, stack);  // copied in
            dispose_Chunk3Stack(&stack);
            stream_slots_spawn++;
            processed++;
        }
    }
    zox_sys_on_end();
} zoxd_system(terrain_stream_queue_system);
