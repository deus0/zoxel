#include "block.c"
#include "texture.c"
entity prefab_block;
entity prefab_vox_texture;  // QUESTION: Should I move this to textures?

void spawn_prefabs_blocks(ecs *world) {
    const int2 size = int2_single(powers_of_two[block_depth]);
    prefab_texture_noise = spawn_prefab_texture_noise(world, size);
    prefab_texture_water = spawn_prefab_texture_water(world, size);
    prefab_block = spawn_prefab_block(world);
    prefab_vox_texture = spawn_prefab_vox_texture(world, prefab_texture, block_depth);
}
