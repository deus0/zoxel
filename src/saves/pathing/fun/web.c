#ifdef zox_web
byte initialize_pathing_web(
    const char** data_path,
    const char** resources_path,
    const char** resources_path_game)
{
    *data_path = "/";
    *resources_path = "/res";
    *resources_path_game = NULL;

    if (!path_exists(*resources_path)) {
        zox_loge("Resources Path did not exist [%s]",
            *resources_path);
        return EXIT_FAILURE;
    }

    zox_logv("data_path %s", *data_path);
    zox_logv("resources_path %s", *resources_path);

    return EXIT_SUCCESS;
}

#endif
