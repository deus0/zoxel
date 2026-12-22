// A chunk's light, the last of its generate steps (core Generating, src/_/fun/generate.c): its observer adds its tags
//  and counts them, and each system waits till its own are all that's left (GenerateCounter), its voxel steps done
//  - a loaded chunk has no voxel steps (each step's observer skips saves.Loaded): its light alone
//  - then meshed (VoxelNodeDirty); a sunny chunk's mesh after its sunlight (GenerateChunkSunlit)
//  - its light steps left: chunk_light_steps (fun/fetch.c)

void sunny_chunk_generated_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        if (counter->value > chunk_light_steps(world, e)) {
            continue;
        }
        if (zox_lighting) {
            zox_add(e, GenerateSunlight);
            zox_add(e, GenerateEmitterLight);
            // lit for its voxels as made: what came in while they were made cleared, its neighbours' light into it
            //  (lights3/fun/relight.c)
            chunk_lights_clear(world, e);
            chunk_relight_from_neighbors(world, e);
        }
        generate_step_end(world, e, zox_id(GenerateChunkLight), counter);
    }
    zox_sys_on_end();
} zoxd_system(sunny_chunk_generated_system);

// a sunny chunk's sunlight done (!GenerateSunlight): meshed
void sunny_chunk_sunlit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        if (counter->value > 1) {
            continue;
        }
        zox_add(e, VoxelNodeDirty);
        generate_step_end(world, e, zox_id(GenerateChunkSunlit), counter);
    }
    zox_sys_on_end();
} zoxd_system(sunny_chunk_sunlit_system);

// NOTE Our chunk generation ends here
void chunk_generated_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        if (counter->value > 1) {
            continue;
        }
        if (zox_lighting) {
            zox_add(e, GenerateEmitterLight);
            // lit for its voxels as made (what came in while they were made cleared), then its neighbours' light
            //  into it: a sunbeam from above, floods from the sides (lights3/fun/relight.c); regenerated for a lod
            //  under an air chunk that wasn't, it stayed dark
            chunk_lights_clear(world, e);
            chunk_relight_from_neighbors(world, e);
        }
        zox_add(e, VoxelNodeDirty);
        generate_step_end(world, e, zox_id(GenerateChunkLight), counter);
    }
    zox_sys_on_end();
} zoxd_system(chunk_generated_system);

// a chunk starts generating: its light is work to do, a sunny chunk's sunlight before its mesh too
void chunk_light_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateChunkLight));
}

void chunk_sunlit_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateChunkSunlit));
}
