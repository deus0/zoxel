#include "save.c"
#ifdef zox_sdl
    #include "wav.c"
#endif

void dispose_files_sounds() {
    if (!files_hashmap_sounds) {
        zox_loge("cannot dispose null files_hashmap_sounds")
    } else {
        zox_logv("Disposing [%i] [sounds]", files_hashmap_sounds->size);
        string_hashmap_dispose(files_hashmap_sounds);
        files_hashmap_sounds = NULL;
        free(files_sounds);
        files_sounds = NULL;
    }
}
