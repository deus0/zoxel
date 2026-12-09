// settings given as launch args (i.e. --tiny) win over the settings file, like new user input
#define zox_settings_args_max 32
const char* zox_settings_from_args[zox_settings_args_max];
int zox_settings_from_args_count = 0;

void zox_settings_set_by_args(const char* name) {
    for (int i = 0; i < zox_settings_from_args_count; i++) {
        if (!strcmp(zox_settings_from_args[i], name)) {
            return;
        }
    }
    if (zox_settings_from_args_count < zox_settings_args_max) {
        zox_settings_from_args[zox_settings_from_args_count++] = name;
    }
}

byte zox_settings_is_from_args(const char* name) {
    for (int i = 0; i < zox_settings_from_args_count; i++) {
        if (!strcmp(zox_settings_from_args[i], name)) {
            return 1;
        }
    }
    return 0;
}
