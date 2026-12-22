// tst: sdl_text_input, typing (sdl's text input event, through sdl_events_system) reaches a focused input field
//  - input_field (_.c) types with add_text_typed, this is the step before it: sdl's event
//  - a physical keyboard's keys still edit it (backspace), the platform's keyboard is in addition to it
//  - sdl's text input (the platform's keyboard) on while it's focused, at its area, off after
//  - run: bash bsh/tst.sh sdl_text_input
void zox_tst_sdl_text_push(ecs* world, SDL_Event* event) {
    SDL_Window* window = zox_valid(main_app) ? zox_getv(main_app, SDLWindow) : NULL;
    event->window.windowID = window ? SDL_GetWindowID(window) : 0;
    SDL_PushEvent(event);
}

int zox_tst_sdl_text_frames = 0;
int zox_tst_sdl_text_stage = 0;

entity zox_tst_sdl_keyboard = 0;   // a keyboard's backspace, after the typing
char zox_tst_sdl_field_erased[64];
int zox_tst_sdl_text_off = 0;       // frames focused with sdl's text input off
byte zox_tst_sdl_text_area = 0;     // its area (the platform keyboard's place) set
byte zox_tst_sdl_text_after = 1;    // text input on after the unfocus
entity zox_tst_sdl_field = 0;
char zox_tst_sdl_field_value[64];

byte zox_tst_sdl_text_input_ready(ecs* world) {
    const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    zox_tst_sdl_text_frames++;
    if (zox_tst_sdl_text_stage == 0) {
        // an input field (as input_field)
        zox_tst_sdl_field = spawn_button(world, prefab_button, canvas, "Realm", int2_zero, int2_zero, float2_half,
            zox_alignment_centre, 24, (byte2) { 6, 4 }, style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)), style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button))).x;
        zox_add(zox_tst_sdl_field, TextInput);
        zox_setv(zox_tst_sdl_field, ClickEvent, &on_click_input_field);
        zox_tst_sdl_text_stage = 1;
        zox_tst_sdl_text_frames = 0;
        return 0;
    }
    if (zox_tst_sdl_text_stage == 1) {
        zox_tst_waiting = "the field's label";
        const entity label = input_field_label(world, zox_tst_sdl_field);
        char* text = zox_valid(label) ? get_zext_text(zox_get(label, TextData)) : NULL;
        const byte shown = text && !strcmp(text, "Realm");
        free(text);
        if (!shown) {
            return 0;
        }
        on_click_input_field(world, (ClickEventData) { .clicker = dbg_player, .clicked = zox_tst_sdl_field });
        // typed: sdl's text event, through sdl_events_system
        SDL_Event event = { 0 };
        event.type = SDL_EVENT_TEXT_INPUT;
        event.text.text = " Zox";
        zox_tst_sdl_text_push(world, &event);
        zox_tst_sdl_text_stage = 2;
        zox_tst_sdl_text_frames = 0;
        return 0;
    }
    SDL_Window* window = zox_getv(main_app, SDLWindow);
    if (zox_tst_sdl_text_stage == 3) {
        zox_tst_waiting = "text input stopped";
        zox_tst_sdl_text_after = SDL_TextInputActive(window);
        return !zox_tst_sdl_text_after || zox_tst_sdl_text_frames >= 3;
    }
    zox_tst_waiting = "the field to take the typing";
    // text input on (sdl_events_system starts it the frame after the focus) and kept on while it's focused
    zox_tst_sdl_text_off += zox_tst_sdl_text_frames > 1 && !SDL_TextInputActive(window);
    SDL_Rect area = { 0 };
    SDL_GetTextInputArea(window, &area, NULL);
    zox_tst_sdl_text_area = area.w > 0 && area.h > 0;
    if (!zox_tst_sdl_keyboard) {
        char* value = input_field_value(world, zox_tst_sdl_field);
        snprintf(zox_tst_sdl_field_value, sizeof(zox_tst_sdl_field_value), "%s", value);
        free(value);
    }
    if ((strcmp(zox_tst_sdl_field_value, "Realm Zox") || zox_tst_sdl_text_frames < 6) && zox_tst_sdl_text_frames < 30) {
        return 0;
    }
    // a physical keyboard's keys still edit it: backspace
    if (!zox_tst_sdl_keyboard) {
        zox_tst_sdl_keyboard = spawn_keyboard(world, prefab_keyboard);
        keyboard_set_key(world, keyboard_get_key(world, zox_tst_sdl_keyboard, zox_key_backspace), 1);
        return 0;
    }
    char* erased = input_field_value(world, zox_tst_sdl_field);
    snprintf(zox_tst_sdl_field_erased, sizeof(zox_tst_sdl_field_erased), "%s", erased);
    free(erased);
    if (strcmp(zox_tst_sdl_field_erased, "Realm Zo") && zox_tst_sdl_text_frames < 30) {
        return 0;
    }
    keyboard_set_key(world, keyboard_get_key(world, zox_tst_sdl_keyboard, zox_key_backspace), 0);
    input_field_unfocus(world);
    zox_tst_sdl_text_stage = 3;
    zox_tst_sdl_text_frames = 0;
    return 0;
}

void zox_tst_sdl_text_input_check(ecs* world) {
    (void) world;
    zox_tst_check(!strcmp(zox_tst_sdl_field_value, "Realm Zox"), "an sdl text event (typing \" Zox\") didn't reach the focused field");
    zox_tst_check(!strcmp(zox_tst_sdl_field_erased, "Realm Zo"), "a keyboard's backspace left [%s], not [Realm Zo]", zox_tst_sdl_field_erased);
    zox_tst_check(zox_tst_sdl_text_off == 0, "sdl's text input was off [%i] frames while the field was focused", zox_tst_sdl_text_off);
    zox_tst_check(zox_tst_sdl_text_area, "sdl's text input area wasn't the field's");
    zox_tst_check(!zox_tst_sdl_text_after, "sdl's text input stayed on after the unfocus");
    if (strcmp(zox_tst_sdl_field_value, "Realm Zox")) {
        zox_log("[tst] the field has [%s]", zox_tst_sdl_field_value);
    }
}
