const char* settings_game_name;
byte is_log_settings_io = 0;
byte is_log_save_settings = 0;
byte is_log_load_settings = 0;
byte has_loaded = 0;

// The pathing module owns platform config locations; --nosaves uses its temporary saves root.
const char* get_settings_file(const char *app_name) {
    static char final_path[2048];
    char base_path[1024];
    get_config_directory(app_name, base_path, sizeof(base_path));
    zox_mkdir(base_path);
    snprintf(final_path, sizeof(final_path), "%s%csettings.cfg", base_path, char_slash);
    // the gpu's compiled pipelines beside it (graphics' zox_gpu_cache_file: a first draw's compile skipped next run)
    snprintf(zox_gpu_cache_file, sizeof(zox_gpu_cache_file), "%s%cpipelines.cache", base_path, char_slash);
    return final_path;
}
