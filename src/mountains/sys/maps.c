// a mountain's middle third grows nothing (rock), past it vegetation as the land around
static inline byte mountain_clears_vegetation(int distance, int radius) {
    return distance < radius / 3;
}

// A tunk's mountains added to its height and vegetation maps (GenerateMountains, its work as it starts generating:
//  the observer below), once both are made (its query's !GenerateHeights, !GenerateVegetation) and its region's done
void mountain_map_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TunkLod);
    zox_sys_in(TunkPosition);
    zox_sys_out(GenerateCounter);
    zox_sys_out(VegetationMap);
    zox_sys_out(HeightMap);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TunkLod, lod);
        zox_sys_i(TunkPosition, tunk_position);
        zox_sys_o(GenerateCounter, counter);
        zox_sys_o(VegetationMap, vegetation_map);
        zox_sys_o(HeightMap, height_map);
        if (zox_disable_mountains || zox_flatlands) {
            generate_step_end(world, e, zox_id(GenerateMountains), counter);
            continue;
        }
        // its region and sizes (regions/fun/tunk.c)
        RegionTunk rt;
        if (!region_tunk_begin(world, e, lod->value, tunk_position->value, &rt)) {
            continue;
        }
        const entity region = rt.region;
        const byte terrain_length = rt.terrain_length;
        const int2 map_size = rt.map_size;
#ifdef zox_safety_checks
        if (!made_HeightMap(height_map, lod->value)) {
            zox_logw("Invalid [height_map] in mountain_map_system");
            continue;
        }
        if (!zox_disable_vegetation && !made_VegetationMap(vegetation_map, lod->value)) {
            zox_logw("Invalid [vegetation_map] in mountain_map_system");
            continue;
        }
#endif
        entity mountains[zox_children_capacity];
        uint mountains_length = zox_get_children_by_id(
            world,
            region,
            mountains,
            zox_children_capacity,
            zox_id(Mountain));
        if (dbg_log >= 2) {
            zox_log("Towns found in Tunk [%ix%i]: [%i]",
                tunk_position->value.x,
                tunk_position->value.y,
                mountains_length);
        }
        // drawn over grids of its maps, if one covers it
        byte heights[rt.length * rt.length], vegetation[rt.length * rt.length], covered = 0;
        for (int j = 0; j < mountains_length; j++) {
            const MountainShape mountain = mountain_shape_of(world, mountains[j]);
            // only the columns the mountain covers in this tunk
            int2 position, from, to;
            if (!region_tunk_box(&rt, mountain.position, int2_single(mountain.radius), &from, &to)) {
                continue;
            }
            if (!covered) {
                covered = 1;
                to_array_HeightMap(height_map, lod->value, heights);
                to_array_VegetationMap(vegetation_map, lod->value, vegetation);
            }
            for (position.x = from.x; position.x <= to.x; position.x++) {
                for (position.y = from.y; position.y <= to.y; position.y++) {
                    const int2 global_position = region_tunk_global(&rt, position);
                    const int distance = int2_distance(global_position, mountain.position);
                    if (distance > mountain.radius) {
                        continue;
                    }
                    const int index = int2_array_index(position, map_size);
                    heights[index] = mountain_ground_at(&mountain, global_position, heights[index],
                        render_distance_y * terrain_length - 1);
                    // Clear Vegetation for middle of mountains
                    if (!zox_disable_vegetation && mountain_clears_vegetation(distance, mountain.radius)) {
                        vegetation[index] = 0;
                    }
                }
            }
        }
        if (covered) {
            zox_add(e, TunkMapsDrawn);
            from_array_HeightMap(height_map, lod->value, heights);
            if (!zox_disable_vegetation) {
                from_array_VegetationMap(vegetation_map, lod->value, vegetation);
            }
        }
        generate_step_end(world, e, zox_id(GenerateMountains), counter);
    }
    zox_sys_on_end();
} zoxd_system(mountain_map_system);

// a tunk starts generating (core Generating): its mountains are work to do
void tunk_mountains_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateMountains));
}
