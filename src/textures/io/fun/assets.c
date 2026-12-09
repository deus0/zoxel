void dispose_textures_files(ecs *world, void *ctx) {
    zox_logv(" > disposing [%i] [textures]", files_hashmap_textures->size);
    string_hashmap_dispose(files_hashmap_textures);
    free(files_textures);
    files_hashmap_textures = NULL;
    files_textures = NULL;
}
