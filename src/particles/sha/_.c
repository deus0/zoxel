#include "particle.c"

void zox_shaders_particles(ecs* world) {
    material_particle = spawn_material_particle(world, "material_particle", "particle3D.vert");
    material_particle_mesh = spawn_material_particle(world, "material_particle_mesh", "particle_mesh.vert");
}
