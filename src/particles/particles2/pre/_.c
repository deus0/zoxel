entity prefab_particle2;
entity prefab_particle2_quad;
entity prefab_particle2_emitter;
#include "particle.c"
#include "emitter.c"

void spawn_prefabs_particles2D(ecs* world) {
    prefab_particle2 = spawn_prefab_particle2(world);
    prefab_particle2_quad = spawn_prefab_particle2_mesh(world, prefab_particle2, spawn_particle_mesh_quad(world));
    prefab_particle2_emitter = spawn_prefab_particle2_emitter(world);
}
