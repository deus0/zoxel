entity prefab_particle3D;
entity prefab_particle3_cube;
entity prefab_particle3_quad;
entity prefab_particle3D_emitter;
#include "particle.c"
#include "emitter.c"


void spawn_prefabs_particles3D(ecs *world) {
    prefab_particle3D = spawn_prefab_particle3(world);
    prefab_particle3_cube = spawn_prefab_particle3_mesh(world, prefab_particle3D, spawn_particle_mesh_cube(world));
    prefab_particle3_quad = spawn_prefab_particle3_mesh(world, prefab_particle3D, zox_get_link(world, prefab_particle2_quad, MeshLink));
    prefab_particle3D_emitter = spawn_prefab_particle3D_emitter(world);
    // spawn_particle3D_emitter(world, 0); // testing
}