void on_new_settings_toggle_toggled(
    ecs* world,
    const ToggleEventData* data)
{
    if (!zox_valid(data->e)) {
        zox_loge("Invalid [e] on_new_settings_toggle_toggled");
        return;
    }
    entity e2 = zox_get_link(world, data->e, SettingLink);
    if (!zox_valid(e2)) {
        zox_loge("UI Setting Linked to Invalid [%s]", zox_getn(e2));
        return;
    }
    if (zox_has(e2, SettingUnsupported)) {
        return;     // greyed: its toggle can't be used, this is in case it's reached another way
    }
    zox_set(e2, SettingByte, { data->value });
    zox_add(e2, Dirty);
    zox_add(e2, Refresh);   // the save (setting_save_system on Update), once a frame
    // zoxs_set_byte(world, name, data->value);
}

void on_settings_slide(
    ecs* world,
    const SlideEventData* data)
{
    byte dbg_log = 0;
    entity slider = zox_get_parent(world, data->dragged);
    entity text = zox_get_child_by_id(world, slider, zox_id(Text));
    entity e2 = zox_get_link(world, slider, SettingLink);
    if (!zox_valid(e2) || !zox_valid(slider) || !zox_valid(text) || zox_has(e2, SettingUnsupported)) {
        return;
    }
    char new_text[128];
    const ZoxName* name = zox_get(e2, ZoxName);
    if (zox_has(e2, SettingByte)) {
        // byte2 bounds = zox_getv(e2, SettingByteBounds);
        byte value = round(data->value); // bounds.x + round(data->value * (bounds.y - bounds.x));
        SettingByte* setting = zox_getm(e2, SettingByte);
        if (setting->value == value) {
            return;
        }
        setting->value = value;
        snprintf(new_text, 128, "%s [%i]", name->value, value);
        if (dbg_log) {
            zox_log("--Setting Byte Slider [%s]:[%i] - Slide [%f]", zox_get_name(e2), value, data->value); // , bounds.x, bounds.y
        }
    } else if (zox_has(e2, SettingFloat)) {
        zox_set(e2, SettingFloat, { data->value });
        snprintf(new_text, 128, "%s [%.2f]", name->value, data->value);
    }
    zox_add(e2, Dirty);
    zox_add(e2, Refresh);   // the save (setting_save_system on Update), once a frame
    TextData* text_data = zox_getm(text, TextData);
    if (!is_zext(text_data, new_text)) {
        set_zext(text_data, new_text);
        zox_add(text, Refresh);
    }
    // zox_log("Slider [%s] and Setting [%s]: %f", zox_get_name(slider), zox_get_name(e2), data->value);
}

// the options menu's tabs: each setting shows on one (its SettingTab tag), the menu shows a tab at a time
#define menu_options_tabs_count 5
const char* menu_options_tab_names[menu_options_tabs_count] = { "Video", "Sound", "Inputs", "World", "Game" };
byte menu_options_tab = 0;      // the tab shown, kept while the game runs
// The options menu's tabs. Debug settings are available through the in-game terminal.
byte menu_options_shown[menu_options_tabs_count];
byte menu_options_shown_count = 0;     // settings tabs shown, About after them

static inline entity menu_options_tab_id(ecs* world, byte tab) {
    const entity ids[menu_options_tabs_count] = { zox_id(SettingTabVideo), zox_id(SettingTabSound),
        zox_id(SettingTabInputs), zox_id(SettingTabWorld), zox_id(SettingTabGame) };
    return ids[tab < menu_options_tabs_count ? tab : 0];
}

// a setting as listed: sliders first (values to drag), then toggles, each by name; a group's (SettingGroupLink)
//  right after its toggle, ordered the same among themselves
typedef struct {
    entity e;
    byte toggle;
    const char* name;
    byte top_toggle;        // its group's toggle, or its own
    const char* top_name;
    byte grouped;
} menu_option;

static int menu_option_compare(const void* a, const void* b) {
    const menu_option* x = a;
    const menu_option* y = b;
    if (x->top_toggle != y->top_toggle) {
        return x->top_toggle - y->top_toggle;
    }
    const int top = strcmp(x->top_name, y->top_name);
    if (top || x->grouped != y->grouped) {
        return top ? top : x->grouped - y->grouped;
    }
    if (x->toggle != y->toggle) {
        return x->toggle - y->toggle;
    }
    return strcmp(x->name, y->name);
}

// a setting's group shown on the same tab, 0 if none
static inline entity menu_option_group(ecs* world, entity e, entity tab) {
    const entity group = zox_get_link(world, e, SettingGroupLink);
    return zox_valid(group) && zox_has_id(group, tab) && zox_has(group, SettingToggle) ? group : 0;
}

#define menu_options_tab_max 64     // settings a tab lists

// the strip's tab picked: remembered for the menu's next opening
void on_menu_options_tab(ecs* world, const ClickEventData event) {
    const int shown = zox_has(event.clicked, ChildIndex) ? zox_getv(event.clicked, ChildIndex) : -1;
    if (shown >= 0 && shown < menu_options_shown_count) {
        menu_options_tab = menu_options_shown[shown];
    } else if (shown == menu_options_shown_count) {
        menu_options_tab = menu_options_tabs_count;     // About, after the settings tabs
    }
}

// a tab's settings as list elements, sorted (sliders, then toggles, each by name), their settings in options;
//  labels hold the sliders' texts. Returns how many
static inline byte menu_options_tab_elements(ecs* world, entity app, entity tab, SpawnListElement* elements,
    char labels[menu_options_tab_max][128], entity* options)
{
    menu_option sorted[menu_options_tab_max];
    byte count = 0;
    iter it = zox_children(world, app);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e2 = it.entities[i];
            // only those it lists (its types): another kind counted as listed linked past the list's end
            if (!zox_has(e2, Setting) || !zox_has_id(e2, tab) ||
                (!zox_has(e2, SettingToggle) && !zox_has(e2, SettingByteSlider) && !zox_has(e2, SettingFloatSlider))) {
                continue;
            }
            const ZoxName* name = zox_get(e2, ZoxName);
            if (disable_terrain_lods && zox_has(e2, SettingNearRD)) {   // no lods: one distance
                continue;
            }
            if (count >= menu_options_tab_max) {
                zox_loge("Too many options on a tab [%i]", count);
                continue;
            }
            const byte slider = !zox_has(e2, SettingToggle);
            const entity group = menu_option_group(world, e2, tab);
            sorted[count++] = (menu_option) { e2, !slider, name->value, group ? 1 : !slider,
                group ? zox_get(group, ZoxName)->value : name->value, group != 0 };
        }
    }
    qsort(sorted, count, sizeof(menu_option), menu_option_compare);
    for (byte k = 0; k < count; k++) {
        const entity e2 = sorted[k].e;
        const ZoxName* name = zox_get(e2, ZoxName);
        options[k] = e2;
        // unsupported here: greyed and unusable (a toggle shown off), its tooltip says why
        const byte unsupported = zox_has(e2, SettingUnsupported);
        if (zox_has(e2, SettingByteSlider)) {
            const byte value = zox_getv(e2, SettingByte);
            snprintf(labels[k], 128, "%s [%i]", name->value, value);
            elements[k] = (SpawnListElement) {
                .type = list_element_type_slider,
                .on_slide = { &on_settings_slide },
                .text = labels[k],
                .value = (float) value,
                .value_bounds = byte2_to_float2(zox_getv(e2, SettingByteBounds)),
                .disabled = unsupported,
                .tooltip = unsupported ? "Not supported on this device" : NULL,
            };
        } else if (zox_has(e2, SettingToggle)) {
            elements[k] = (SpawnListElement) {
                .type = list_element_type_toggle,
                .on_toggle = { &on_new_settings_toggle_toggled },
                .text = name->value,
                .value = unsupported ? 0 : zox_getv(e2, SettingByte),
                .disabled = unsupported,
                .tooltip = unsupported ? "Not supported on this device" : NULL,
            };
        } else {
            const float value = zox_getv(e2, SettingFloat);
            snprintf(labels[k], 128, "%s [%.2f]", name->value, value);
            elements[k] = (SpawnListElement) {
                .type = list_element_type_slider,
                .on_slide = { &on_settings_slide },
                .text = labels[k],
                .value = value,
                .value_bounds = zox_getv(e2, SettingFloatBounds),
                .disabled = unsupported,
                .tooltip = unsupported ? "Not supported on this device" : NULL,
            };
        }
    }
    return count;
}

// a tab's toggle groups: each grouped setting's row in its toggle's panel (ui toggle_group), shown while it's on
//  (spawned in a click, deferred: the toggle's spawn ActiveStateDirty shows or hides them once they're linked)
static inline void menu_options_groups(ecs* world, entity tab, const entity* options, const entity* rows, byte count) {
    for (byte k = 0; k < count; k++) {
        const entity group = menu_option_group(world, options[k], tab);
        for (byte j = 0; group && j < count; j++) {
            if (options[j] == group) {
                toggle_group_add(world, rows[j], rows[k]);
            }
        }
    }
}

#define zox_discord_url "https://discord.gg/cQz3H3Nvt"

// About's Discord button: the invite opened in the browser
void on_menu_about_discord(ecs* world, const ClickEventData event) {
    zox_app_open_url(zox_discord_url);
}

extern entity spawn_menu_options(ecs*, entity, entity, int2, float2);

// a player's options menu opened again, its values and sizes the settings' now
void reopen_menu_options(ecs* world, entity player) {
    const entity paused = get_pause_options(world);
    const entity canvas = paused ? zox_get_parent(world, paused) : zox_get_link(world, player, CanvasLink);
    const entity menu = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(MenuOptions)) : 0;
    if (!zox_valid(menu)) {
        return;
    }
    close_ui_related_tooltip(world, menu);
    zox_delete(menu);
    spawn_menu_options(world, player, canvas, int2_zero, float2_half);
}

// the UI Scale slider let go (its handle's Dirty, its drag over): the menu again at the new scale, not while it's
//  dragged, the slider would leave the pointer
void ui_scale_released_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(DraggableState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DraggableState, state);
        const entity setting = zox_get_link(world, zox_get_parent(world, e), SettingLink);
        if (state->value || !zox_valid(setting) || !zox_has(setting, SettingUIScale)) {
            continue;
        }
        entity canvas = e;
        while (zox_valid(canvas) && !zox_has(canvas, Canvas)) {
            canvas = zox_get_parent(world, canvas);
        }
        // the shared canvas is no player's: the first's
        const entity player = !zox_valid(canvas) ? 0 : canvas == shared_canvas ? zox_players[0] : zox_get_link(world, canvas, PlayerLink);
        if (zox_valid(player)) {
            reopen_menu_options(world, player);
        }
    }
}

// About's Reset button: every setting back to its default, the window reopened (on About) to show their values
void on_menu_about_reset(ecs* world, const ClickEventData event) {
    const entity player = event.clicker;
    reset_settings(world, zox_get_parent(world, zox_get_parent(world, player)));
    reopen_menu_options(world, player);
}

// the options menu: a window of tabs (ui/windows/ins/tabs.c), a tab's settings each, the last tab picked shown
entity spawn_menu_options(
    ecs *world,
    entity player,
    entity canvas,
    int2 position,
    float2 anchor)
{
    const byte header_font_size = zox_huds_header_font_size * ui_scale;
    const byte list_font_size = zox_huds_element_font_size * ui_scale;
    const byte2 list_padding = byte2_single(zox_huds_list_padding * ui_scale);
    const entity game = zox_get_parent(world, player);
    const entity app = zox_get_parent(world, game);
    SpawnListElement elements[menu_options_tabs_count][menu_options_tab_max];
    char labels[menu_options_tabs_count][menu_options_tab_max][128];
    entity options[menu_options_tabs_count][menu_options_tab_max];
    entity spawned[menu_options_tabs_count][menu_options_tab_max];
    byte counts[menu_options_tabs_count];
    // the tabs with settings, shown
    const char* names[menu_options_tabs_count + 1];
    SpawnListElement* tab_elements[menu_options_tabs_count + 1];
    entity* tab_spawned[menu_options_tabs_count + 1];
    byte shown_counts[menu_options_tabs_count + 1];
    byte shown = 0, active = 0;
    for (byte t = 0; t < menu_options_tabs_count; t++) {
        counts[t] = menu_options_tab_elements(world, app, menu_options_tab_id(world, t), elements[t], labels[t], options[t]);
        if (!counts[t]) {
            continue;
        }
        active = t == menu_options_tab ? shown : active;
        menu_options_shown[shown] = t;
        names[shown] = menu_options_tab_names[t];
        tab_elements[shown] = elements[t];
        tab_spawned[shown] = spawned[t];
        shown_counts[shown] = counts[t];
        shown++;
    }
    menu_options_shown_count = shown;
    // About: what this build draws with, as labels (no settings)
    const char* backends[] = { "Headless", "OpenGL", "Vulkan", "DirectX" };
    char about_labels[4][64];
    snprintf(about_labels[0], 64, "Renderer [%s]", backends[render_backend < 4 ? render_backend : 0]);
    snprintf(about_labels[1], 64, "Multiview [%s]", zox_gpu_multiview ? "on" : "off");
    snprintf(about_labels[2], 64, "Built [%s %s]", __DATE__, __TIME__);
    snprintf(about_labels[3], 64, "Flecs [%i.%i.%i]", FLECS_VERSION_MAJOR, FLECS_VERSION_MINOR, FLECS_VERSION_PATCH);
    SpawnListElement about[7];
    entity about_spawned[7];
    about[0] = (SpawnListElement) { .type = list_element_type_label, .text = "Experimental",
        .tooltip = "Updates might break old saves" };
    for (byte k = 0; k < 4; k++) {
        about[k + 1] = (SpawnListElement) { .type = list_element_type_label, .text = about_labels[k] };
    }
    about[5] = (SpawnListElement) { .type = list_element_type_button, .text = "Discord",
        .on_click = { &on_menu_about_discord } };
    about[6] = (SpawnListElement) { .type = list_element_type_button, .text = "Reset",
        .on_click = { &on_menu_about_reset }, .tooltip = "Every setting back to its default" };
    active = menu_options_tab == menu_options_tabs_count ? shown : active;
    names[shown] = "About";
    tab_elements[shown] = about;
    tab_spawned[shown] = about_spawned;
    shown_counts[shown] = 7;
    shown++;
    const entity2 e2 = spawn_window_tabs(world, prefab_window, canvas, "Ponder", header_font_size, list_font_size,
        (ClickEvent) { &button_event_menu_main }, zox_huds_window_alignment, zox_huds_window_anchor, list_padding,
        shown, names, tab_elements, shown_counts, 6, active,
        (ClickEvent) { &on_menu_options_tab }, tab_spawned);
    const entity e = e2.x;
    if (!e) {
        return 0;
    }
    zox_name("menu_options");
    zox_add(e, MenuOptions);
    for (byte t = 0; t < menu_options_tabs_count; t++) {
        for (byte k = 0; k < counts[t]; k++) {
            zox_link(world, spawned[t][k], SettingLink, options[t][k]);
        }
        menu_options_groups(world, menu_options_tab_id(world, t), options[t], spawned[t], counts[t]);
    }
    return e;
}
