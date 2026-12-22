// Plans a region's worms (fun/plan.c) and spawns them as its children, all in before it's done generating (what chunks
//  wait on)
//  - its mouths are placement zones apart from the mountains, towns and dungeons, so it waits till its own work is all
//    that's left (GenerateCounter): their modules load after this one, their tags can't be named here

// dry ground for a mouth, a place the region's zones leave, 0 if none
static inline byte cave_mouth_place(const CavePlan* plan, RegionZones* zones, uint* rng, float3* mouth) {
    const byte2 size = byte2_single(cave_mouth_size), size_end = byte2_single(cave_mouth_size + 1);
    for (byte i = 0; i < cave_mouth_tries; i++) {
        int2 position;
        byte2 placed;
        if (!region_zones_place_rect(zones, seed_next(rng) >> 1, plan->position, plan->size, byte2_single(cave_joint_reach),
            size, size_end, byte2_zero, 100, &position, &placed)) {
            return 0;
        }
        if (terrain_rect_wet_share(plan->heights, position, placed, plan->sea) == 0) {
            *mouth = (float3) { position.x + 0.5f, terrain_height_at(plan->heights, position) + 1, position.y + 0.5f };
            return 1;
        }
        zones->rects--;
    }
    return 0;
}

static void cave_worms_spawn(ecs* world, entity region, uint seed, const CavePlan* plan) {
    // each edge's joints: the two low edges, then the two high
    CaveJoint joints[cave_joints_max];
    for (byte i = 0; i < cave_joints_max; i++) {
        const byte edge = i / cave_edge_joints;
        const int side = edge < 2 ? -1 : 1;
        const int2 beside = int2_add(plan->position, edge % 2 ? (int2) { 0, side * plan->size.y } : (int2) { side * plan->size.x, 0 });
        joints[i] = cave_joint(plan, beside, i % cave_edge_joints);
    }
    uint rng = seed_stream(seed, 9);
    const byte throughs = cave_joints_max / 2;
    byte ends[cave_joints_max / 2];
    for (byte i = 0; i < throughs; i++) {
        ends[i] = throughs + i;
    }
    seed_next_shuffle(&rng, ends, throughs);
    CaveSegments worms[cave_joints_max / 2] = { 0 };
    for (byte i = 0; i < throughs; i++) {
        const CaveJoint* a = &joints[i];
        const CaveJoint* b = &joints[ends[i]];
        add_to_CaveSegments(&worms[i], (CaveSegment) { a->outer, a->inner, a->radius });
        cave_walk(plan, seed_next(&rng), a->inner, b->inner, 0, &worms[i]);
        add_to_CaveSegments(&worms[i], (CaveSegment) { b->inner, b->outer, b->radius });
        spawn_cave_worm(world, prefab_cave_worm, region, &worms[i], 0);
    }
    for (byte i = 1; i < throughs; i++) {
        float3 to;
        const float3 from = worms[i].value[worms[i].length / 2].start;
        if (cave_nearest(&worms[i - 1], 1, from, FLT_MAX, &to)) {
            CaveSegments link = { 0 };
            cave_walk(plan, seed_next(&rng), from, to, 0, &link);
            spawn_cave_worm(world, prefab_cave_worm, region, &link, 0);
            dispose_CaveSegments(&link);
        }
    }
    RegionZones zones;
    region_zones_find(world, region, &zones);
    const byte mouths = seed_next_range(&rng, cave_mouths_min, cave_mouths_max + 1);
    for (byte i = 0; i < mouths; i++) {
        float3 from, to;
        if (cave_mouth_place(plan, &zones, &rng, &from) && cave_nearest(worms, throughs, from, cave_slope, &to)) {
            CaveSegments mouth = { 0 };
            cave_walk(plan, seed_next(&rng), from, to, 1, &mouth);
            spawn_cave_worm(world, prefab_cave_worm, region, &mouth, 1);
            dispose_CaveSegments(&mouth);
        }
    }
    for (byte i = 0; i < throughs; i++) {
        dispose_CaveSegments(&worms[i]);
    }
}

void caves_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(BlockPosition2);
    zox_sys_in(BlockSize2);
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockPosition2, position);
        zox_sys_i(BlockSize2, size);
        zox_sys_o(GenerateCounter, counter);
        if (counter->value > 1) {
            continue;
        }
        // a bare terrain has no heights, nothing to dig in; a region of a few blocks no room for its edges' joints
        const entity terrain = zox_get_parent(world, e);
        TerrainHeights heights;
        const byte room = int_min(size->value.x, size->value.y) / cave_edge_joints > cave_joint_reach * 4;
        if (!zox_disable_caves && room && terrain_heights_begin(world, terrain, &heights)) {
            const CavePlan plan = { &heights, seed_of(heights.seed, "cave joint", 0), terrain_sea_height * render_distance_y,
                1 - render_distance_y * heights.terrain_length, position->value, size->value };
            cave_worms_spawn(world, e, seed->value, &plan);
        }
        generate_step_end(world, e, zox_id(GenerateCaves), counter);
    }
    zox_sys_on_end();
} zoxd_system(caves_spawn_system);

// a region starts generating (core Generating): its caves are work to do
void region_caves_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateCaves));
}
