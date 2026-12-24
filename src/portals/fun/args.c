// a launch argument's number within its bounds, or it's left as it was with a warning
static byte portal_arg_number(const char* name, const char* text, float2 bounds, float* value) {
    double number;
    if (!parse_arg_number(text, &number) || number < bounds.x || number > bounds.y) {
        zox_logw("[%s] expects a number from [%g] to [%g]", name, bounds.x, bounds.y);
        return 0;
    }
    *value = (float) number;
    return 1;
}

void process_arguments_portals(ecs* world, char* args[], int count) {
    (void) world;
    float value;
    for (int i = 1; i < count - 1; i++) {
        const char* name = args[i];
        const char* text = args[i + 1];
        if (strcmp(name, "--portal-scale") == 0 && portal_arg_number(name, text, (float2) { portal_view_scale_least, 1 }, &value)) {
            portal_view_scale = value;
        } else if (strcmp(name, "--portal-distance") == 0 && portal_arg_number(name, text, (float2) { 0, 10000 }, &value)) {
            portal_view_distance = value;
        } else if (strcmp(name, "--portal-rate") == 0 && portal_arg_number(name, text, (float2) { 1, 255 }, &value)) {
            portal_view_rate = (byte) value;
        } else if (strcmp(name, "--portal-views") == 0 && portal_arg_number(name, text, (float2) { 0, 255 }, &value)) {
            portal_views_most = (byte) value;
        } else if (strcmp(name, "--portal-depth") == 0 && portal_arg_number(name, text, (float2) { 1, portal_view_depth_most }, &value)) {
            portal_view_depth = (byte) value;
        } else if (strcmp(name, "--portal-far") == 0 && portal_arg_number(name, text, (float2) { 1, 64 }, &value)) {
            portal_stream_far = (byte) value;
        }
    }
}
