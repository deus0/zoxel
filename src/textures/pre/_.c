#include "texture.c"
#include "noise_texture.c"
#include "dirt_texture.c"
#include "tilemap.c"
entity prefab_texture;
entity prefab_texture_noise;
entity prefab_tilemap;
entity prefab_texture_water;

void spawn_prefabs_textures_core(ecs *world) {
    prefab_texture = spawn_prefab_texture(world, int2_single(16));
    prefab_tilemap = spawn_prefab_tilemap(world);
}
