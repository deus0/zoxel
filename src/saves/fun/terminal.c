// --nosaves: saves go to a throwaway folder, so runs (tests) don't fill the real save folder
//  - a test's setup can set zox_saves_root first, --nosaves keeps it
//  - bash bsh/tst.sh passes it, and deletes the folder after each run
//  - zox_tst_settings=<settings.cfg>: copied in as its settings, to run like real play (i.e. the user's Block Res)
void process_arguments_saves(ecs *world, char* args[], int count) {
    (void) world;
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--nosaves") != 0) {
            continue;
        }
        set_no_saves(1);
        zox_settings_set_by_args("No Saves");
        zox_logv("+ [nosaves] saving to [%s]", zox_saves_root);
        const char* real_settings = getenv("zox_tst_settings");
        if (real_settings && real_settings[0]) {
            char settings[1024];
            snprintf(settings, sizeof(settings), "%s/settings.cfg", zox_saves_root);
            if (!zox_copy_file(real_settings, settings)) {
                zox_loge("[nosaves] couldn't copy settings [%s]", real_settings);
            } else {
                zox_logv("+ [nosaves] settings are a copy of [%s]", real_settings);
            }
        }
    }
}
