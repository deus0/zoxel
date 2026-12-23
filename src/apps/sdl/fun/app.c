void zox_app_set_position(ecs *world, entity e, int2 position) {
    SDL_Window* sdl_window = zox_getv(e, SDLWindow);
    SDL_SetWindowPosition(sdl_window, position.x, position.y);
#ifdef zox_sdl3
    zox_sdl_read_hdr_headroom(sdl_window);
#endif
    zox_setv(e, WindowPosition, position);
}


int get_sdl_window_header_size(ecs* world, entity e) {
    SDL_Window* sdl_window = zox_getv(e, SDLWindow);
    int top, left, bottom, right;
    if (!SDL_GetWindowBordersSize(sdl_window, &top, &left, &bottom, &right)) {
        return top;
    } else {
        return 0;
    }
}

int2 get_window_size_without_header(ecs* world, entity e, int2 window_size) {
    return int2_sub(window_size, (int2) { 0, get_sdl_window_header_size(world, e) });
}

// this should... account for taskbar too?
int2 get_maximized_size(ecs* world, entity e) {
    return int2_sub(get_screen_size(), (int2) { 0, get_sdl_window_header_size(world, e) });
}

void zox_app_set_monitor_e(ecs *world, entity e, byte monitor) {
    SDL_Window* sdl_window = zox_getv(e, SDLWindow);
    zox_app_set_monitor(sdl_window, monitor, 1);
    zox_set(e, WindowMonitor, { monitor });
}

void zox_app_set_size(
    ecs *world,
    entity e,
    int2 size)
{
    SDL_Window* sdl_window = zox_getv(e, SDLWindow);
    zox_sdl_window_size(sdl_window, size);
    if (!int2_equals(size, zox_getv(e, WindowSize))) {
        zox_set(e, WindowSize, { size })
        zox_add(e, WindowSizeDirty);
    }
}

void on_sdl_window_restored(ecs *world, entity e) {
    if (!zox_has(e, WindowSize)) {
        zox_loge("invalid app [%lu]", e);
        return;
    }
    SDL_Window* sdl_window = zox_getv(e, SDLWindow);
    int2 size = zox_getv(e, WindowSizeRestore);
    int2 position = zox_getv(e, WindowPositionRestore);
    if (size.x == 0 && size.y == 0) {
        int2 screen_size = get_screen_size();
        size.x = screen_size.x / 2;
        size.y = screen_size.y / 2;
    }
    SDL_SetWindowSize(sdl_window, size.x, size.y);
    SDL_SetWindowPosition(sdl_window, position.x, position.y);
    zox_set(e, WindowSize, { size });
    zox_add(e, WindowSizeDirty);
    zox_logv(" > setting to window: position [%ix%i] size [%ix%i]",
        position.x,
        position.y,
        size.x,
        size.y);
}

void zox_set_app_fullscreen(
    ecs* world,
    entity e,
    byte fullscreen)
{
    if (!zox_valid(e) ||
        !zox_has(e, WindowFullscreen))
    {
        zox_loge("invalid app in [zox_set_app_fullscreen]");
        return;
    }
    zox_setv(e, WindowFullscreen, fullscreen);
    byte monitor = zox_getv(e, WindowMonitor);
    if (!zox_has(e, SDLWindow)) {
        return;
    }
    const SDLWindow* window = zox_get(e, SDLWindow);
    zox_app_set_fullscreen(
        window->value,
        monitor,
        fullscreen);
    // windowed: back as the app was, maximized or its own restore size and position; sdl3 left it unmaximized at
    //  the fullscreen size (2560x1440 on a 2560x1440 screen, past the screen's edges, tst sdl_window_mode)
    if (!fullscreen) {
        if (zox_getv(e, WindowMaximized)) {
            zox_app_set_maximized(window->value, 1);
        } else {
            on_sdl_window_restored(world, e);
        }
    }
}

// sdl implementation for maximized state
void zox_set_app_maximized(
    ecs* world,
    entity e,
    byte maximized)
{
    if (!zox_valid(e) || !zox_has(e, WindowFullscreen)) {
        zox_loge("invalid app in [zox_set_app_fullscreen]")
        return;
    }
    byte fullscreen = zox_getv(e, WindowFullscreen);
    zox_set(e, WindowMaximized, { maximized });
    if (!fullscreen) {
        int2 size;
        int2 position;
        if (maximized) {
            size = get_maximized_size(world, e);
            // position = int2_half(get_screen_size());
            zox_logv("+ maximizing app [%ix%i]", size.x, size.y);
            zox_app_set_size(world, e, size);
        } else {
            int2 restore_size = zox_getv(e, WindowSizeRestore);
            int2 restore_position = zox_getv(e, WindowPositionRestore);
            size = restore_size;
            position = restore_position;
            zox_logv("+ restoring app [%ix%i] at [%ix%i]", size.x, size.y, position.x, position.y);
            zox_app_set_size(world, e, size);
            zox_app_set_position(world, e, position);
        }
    }
}

static inline byte load_app_icon(
    SDL_Window* window,
    const char *icon_path)
{
    if (!window || !icon_path) {
        zox_loge("Invalid arguments in [load_app_icon]");
        return 0;
    }
    SDL_Surface *surface = SDL_LoadBMP(icon_path);
    if (!surface) {
        zox_loge("Failed to load app icon '%s': %s", icon_path, SDL_GetError());
        return 0;
    }
#ifdef zox_sdl3
    if (!SDL_SetWindowIcon(window, surface)) {
        // fails on wayland and hidden windows (tests), the window works without it
        zox_logv("SDL_SetWindowIcon failed: %s", SDL_GetError());
        zox_sdl_dispose_surface(surface);
        return 0;
    }
#else
    SDL_SetWindowIcon(window, surface);
#endif
    zox_sdl_dispose_surface(surface);
    zox_log("Loaded App Icon at [%s]", icon_path);
    return 1;
}

// SDL_Surface *surface = IMG_Load(icon_path); //  (SDL_Surface*)

// extern byte load_app_icon(SDL_Window*, const char*);

// a file in a resources folder's textures, NULL if there's no path (the caller frees it)
static inline char* texture_file_path(const char* resources, const char* texture_name) {
    char* path_textures = concat_file_path(resources, "textures");
    char* path = path_textures ? concat_file_path(path_textures, texture_name) : NULL;
    free(path_textures);
    return path;
}

byte spawn_window_icon(ecs *world, entity app, const char* texture_name) {
    if (!zox_valid(app) || !zox_has(app, SDLWindow)) {
        zox_loge("App not spawned");
        return 1;
    }
    // the game's own (gam/<game>/res, a dev run; packages have it over the shared one), else the shared one
    char* icon_filepath = resources_path_game ? texture_file_path(resources_path_game, texture_name) : NULL;
    if (icon_filepath && !path_exists(icon_filepath)) {
        free(icon_filepath);
        icon_filepath = NULL;
    }
    if (!icon_filepath) {
        icon_filepath = texture_file_path(resources_path, texture_name);
    }
    if (!icon_filepath) {
        zox_loge("Icon Path not found.");
        return 1;
    }
    const SDLWindow* window = zox_get(app, SDLWindow);
    load_app_icon(window->value, icon_filepath);
    zox_logv("Set Icon [%s]", icon_filepath);
    free(icon_filepath);
    return 0;
}

// a link opened in the browser (sdl2 and sdl3 return failure differently, so it isn't checked)
void zox_app_open_url(const char* url) {
    SDL_OpenURL(url);
}
