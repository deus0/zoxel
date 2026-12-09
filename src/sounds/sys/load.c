#ifdef zox_sdl
void sound_file_load_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(FolderPath);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(FolderPath, path);
        if (!nosounds || !is_verbose) {
            uint samples = 0;
            float length = 0;
            float* values = NULL;
            if (load_wav_data(path->value, &values, &samples, &length, is_verbose)) {
                if (samples > MAX_SOUND_DATA) {
                    samples = MAX_SOUND_DATA;
                }
                SoundData data = { .length = samples, .value = soundpool_alloc(samples) };
                if (data.value) {
                    memcpy(data.value, values, samples * sizeof(float));
                    zox_set_ptr(e, SoundData, data);
                    zox_set(e, SoundLength, { length });
                }
                free(values);
            }
        }
        file_loaded(world, e);
    }
    zox_sys_on_end();
} zoxd_system(sound_file_load_system);
#endif
