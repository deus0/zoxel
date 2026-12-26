#pragma once

extern ecs_entity_t zoxp_begin, zoxp_spawn, zoxp_octree_write, zoxp_octree_read;
extern ecs_entity_t zoxp_update, zoxp_post_update, zoxp_contacts, zoxp_physics, zoxp_follow, zoxp_locals, zoxp_bodies, zoxp_hierarchy;
extern ecs_entity_t zoxp_billboards, zoxp_matrices, zoxp_cameras, zoxp_gpu_upload, zoxp_render;
extern ecs_entity_t zoxp_end, zoxp_cleanup, zoxp_writable;

// aliases, names for what a system does
#define zoxp_state zoxp_update
#define zoxp_initialize zoxp_update
#define zoxp_files zoxp_update
#define zoxp_inputs_enable zoxp_update
#define zoxp_inputs_update zoxp_update
#define zoxp_load zoxp_physics
#define zoxp_save zoxp_post_update
#define zoxp_queue_process zoxp_physics
#define zoxp_inputs_extract zoxp_spawn
#define zoxp_voxels_generate zoxp_octree_write
#define zoxp_voxels_lights zoxp_octree_read
#define zoxp_time zoxp_end
#define zoxp_render_end zoxp_end
#define zoxp_reset zoxp_cleanup
#define zoxp_remove zoxp_cleanup
#define zoxp_destroy zoxp_cleanup
#define zoxp_inputs_reset zoxp_cleanup

entity zox_phase(ecs* world, const char* name) {
    entity e = ecs_entity(world, { .name = name });
    ecs_add_id(world, e, EcsPhase);
    return e;
}

entity zox_phase_after_internal(
    ecs* world,
    const char* name,
    entity after)
{
    entity phase = zox_phase(world, name);
    ecs_add_pair(world, phase, EcsDependsOn, after);
    return phase;
}

// an existing phase put after another (a submodule wrapping the pipeline: profile/dat/phases.c)
void zox_phase_depend(ecs* world, entity phase, entity after) {
    ecs_add_pair(world, phase, EcsDependsOn, after);
}

#define zox_phase_after(T, phase)\
    T = zox_phase_after_internal(world, #T, phase);

// A barrier: every worker finishes the phases before it before any start the phases after (phases alone don't,
//  see doc/thread_safety.md), with one merge and nothing on the main thread:
//  - a writer system declares a staged write of ZoxSync ([out] ZoxSync(), no source), the waiter after it reads
//    ZoxSync on its entity ($this), flecs merges between them (a main thread system would make 2 merges)
//  - both multi threaded and empty, the systems either side stay multi threaded and in order
entity zox_sync_tag;

void zox_barrier_system(iter* it) {
    (void) it;
}

entity zox_phase_barrier(ecs* world, const char* name, entity after) {
    if (!zox_sync_tag) {
        zox_sync_tag = ecs_entity(world, { .name = "ZoxSync" });
        // the waiters' entity, so they're active (run) systems
        const entity holder = ecs_entity(world, { .name = "zox_sync" });
        ecs_add_id(world, holder, zox_sync_tag);
    }
    const entity phase = zox_phase_after_internal(world, name, after);
    char system_name[64];
    const char* suffixes[2] = { "_write", "_wait" };
    const char* queries[2] = { "[out] ZoxSync()", "[none] ZoxSync" };
    for (byte i = 0; i < 2; i++) {
        snprintf(system_name, sizeof(system_name), "%s%s", name, suffixes[i]);
        ecs_system_desc_t desc = { 0 };
        desc.entity = zox_system_entity(world, 0, system_name, phase);
        desc.query.expr = queries[i];
        desc.callback = zox_barrier_system;
        desc.multi_threaded = 1;
        const entity system = ecs_system_init(world, &desc);
        zox_system_on_new(world, system);
    }
    return phase;
}

// the phases, in order (doc/engine/systems.md)
entity zoxp_begin;              // the frame begun: sdl events, the xr frame
entity zoxp_spawn;              // main thread: spawning, inputs read
entity zoxp_gpu_upload;         // main thread: meshes and textures to the gpu
entity zoxp_octree_write;       // voxel octrees written
entity zoxp_octree_read;        // voxel octrees read
entity zoxp_update;             // state, ui, inputs to movement
entity zoxp_post_update;        // the end of the update: saves written, who may touch whom looked for
entity zoxp_contacts;           // after a barrier: what bodies do to each other, every push of the frame in
entity zoxp_physics;            // after a barrier: movement, collisions
entity zoxp_follow;             // after a barrier: what follows moved bodies (trails, ik targets, orbit cameras)
entity zoxp_locals;             // after a barrier: local transforms placed (ui layouts, ik solves)
entity zoxp_bodies;             // bones as bodies on their joints, after every pose: posed by their skeleton's worker, in zoxp_locals too
entity zoxp_hierarchy;          // after a barrier: local to world transforms, down the hierarchy
entity zoxp_billboards;         // after a barrier: billboards face the cameras (their world transforms)
entity zoxp_matrices;           // after a barrier: world transforms to matrices
entity zoxp_cameras;            // view and projection matrices
entity zoxp_render;             // main thread: drawing
entity zoxp_end;                // main thread: time, the frame presented
entity zoxp_cleanup;            // states removed, entities destroyed
entity zoxp_writable;           // immediate: the frame's writable world steps (saves)

// Custom Phases / Pipeline
void initialize_zox_phases(ecs* world) {
    // the first (the profiler's phases wrap them: profile/dat/phases.c)
    zoxp_begin = zox_phase(world, "zoxp_begin");
    zox_phase_after(zoxp_spawn, zoxp_begin);
    zox_phase_after(zoxp_gpu_upload, zoxp_spawn);
    zox_phase_after(zoxp_octree_write, zoxp_gpu_upload);
    // no barrier between octree writes and reads: both lock the octrees they touch (thread_safety.md)
    zox_phase_after(zoxp_octree_read, zoxp_octree_write);
    zox_phase_after(zoxp_update, zoxp_octree_read);
    zox_phase_after(zoxp_post_update, zoxp_update);
    // pushes are given through links (a skeleton's balance, a player's controls, a hit), by another worker than the one that steps
    //  the body: all of them in before the contacts are worked out from them, and those before a body steps
    const entity contacts_sync = zox_phase_barrier(world, "zoxp_contacts_sync", zoxp_post_update);
    zox_phase_after(zoxp_contacts, contacts_sync);
    const entity physics_sync = zox_phase_barrier(world, "zoxp_physics_sync", zoxp_contacts);
    zox_phase_after(zoxp_physics, physics_sync);
    // the transform chain, each step multi threaded, a barrier before each: physics -> follow -> locals ->
    //  hierarchy -> billboards -> matrices, each reads what the step before wrote. Bodies go straight after locals: what poses
    //  a skeleton's bones there walks the skeletons too, so one worker does both (tst pose_frame)
    const entity follow_sync = zox_phase_barrier(world, "zoxp_follow_sync", zoxp_physics);
    zox_phase_after(zoxp_follow, follow_sync);
    const entity locals_sync = zox_phase_barrier(world, "zoxp_locals_sync", zoxp_follow);
    zox_phase_after(zoxp_locals, locals_sync);
    zox_phase_after(zoxp_bodies, zoxp_locals);
    const entity hierarchy_sync = zox_phase_barrier(world, "zoxp_hierarchy_sync", zoxp_bodies);
    zox_phase_after(zoxp_hierarchy, hierarchy_sync);
    const entity billboards_sync = zox_phase_barrier(world, "zoxp_billboards_sync", zoxp_hierarchy);
    zox_phase_after(zoxp_billboards, billboards_sync);
    const entity matrices_sync = zox_phase_barrier(world, "zoxp_matrices_sync", zoxp_billboards);
    zox_phase_after(zoxp_matrices, matrices_sync);
    zox_phase_after(zoxp_cameras, zoxp_matrices);
    zox_phase_after(zoxp_render, zoxp_cameras);
    // zoxp_end (time, present: main thread) straight after zoxp_render, one main thread op, then the cleanup
    //  (multi threaded): between them it made 2 merges (doc/engine/systems.md Audit)
    zox_phase_after(zoxp_end, zoxp_render);
    zox_phase_after(zoxp_cleanup, zoxp_end);
    zox_phase_after(zoxp_writable, zoxp_cleanup);
}
