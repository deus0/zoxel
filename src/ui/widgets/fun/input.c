// input fields: a button to click and type in (TextInput), its value its label's text
//  - clicking one focuses it: text typed (zox_text_typed) goes in, backspace takes a character off, enter or escape
//    unfocuses it, a '_' after its text shows the focus
//  - input_field_value gives its text (without the '_'), input_field_set_value sets it
#define input_field_max_length 24
#define input_submit_max_length 127
entity input_field_focus = 0;

static inline entity input_field_label(ecs* world, entity field) {
    return zox_valid(field) ? zox_get_child_by_id_recursive(world, field, zox_id(Text)) : 0;
}

// its text, without the focus '_' (free it)
char* input_field_value(ecs* world, entity field) {
    const entity label = input_field_label(world, field);
    char* text = zox_valid(label) ? get_zext_text(zox_get(label, TextData)) : NULL;
    if (!text) {
        text = malloc(1);
        text[0] = 0;
    }
    const int length = strlen(text);
    if (field == input_field_focus && length && text[length - 1] == '_') {
        text[length - 1] = 0;
    }
    return text;
}

void input_field_set_value(ecs* world, entity field, const char* value) {
    const entity label = input_field_label(world, field);
    if (!zox_valid(label)) {
        return;
    }
    const int limit = zox_has(field, TextInputMax) ? zox_getv(field, TextInputMax) :
        zox_has(field, TextInputSubmit) ? input_submit_max_length : input_field_max_length;
    char text[input_submit_max_length + 2];
    snprintf(text, sizeof(text), "%.*s%s", limit, value, field == input_field_focus ? "_" : "");
    if (set_entity_text(world, label, text)) {
        zox_add(field, Dirty);
    }
}

// re-sets its text, with or without the '_'
static inline void input_field_refresh(ecs* world, entity field, entity focus) {
    char* value = input_field_value(world, field);
    input_field_focus = focus;
    input_field_set_value(world, field, value);
    free(value);
}

// typing has the keyboard to itself: none of its player's actions are pressed by it
static void input_field_take_keyboard(ecs* world, byte takes) {
    const entity player = zox_valid(local_keyboard) ? zox_get_parent(world, local_keyboard) : 0;
    if (player) {
        set_input_map(world, player, zox_id(MapText), takes);
    }
}

void input_field_unfocus(ecs* world) {
    const entity old = input_field_focus;
    zox_text_input_wanted = 0;
    input_field_take_keyboard(world, 0);
    if (zox_valid(old)) {
        input_field_refresh(world, old, 0);
    }
    input_field_focus = 0;
}

// its screen rect (pointer space), the platform's keyboard placed by it; zero for a 3D field (ahead of the player)
static inline int4 input_field_area(ecs* world, entity field) {
    CanvasViewport viewport;
    if (zox_get_parent_by_id(world, field, zox_id(Canvas3)) ||
        !get_canvas_viewport(world, zox_get_parent_by_id(world, field, zox_id(Canvas)), &viewport)) {
        return int4_zero;
    }
    return get_element_pointer_bounds(world, &viewport, field, zox_getv(field, Position2), zox_getv(field, LayoutSize));
}

void input_field_set_focus(ecs* world, entity field) {
    if (field == input_field_focus) {
        return;
    }
    input_field_unfocus(world);
    if (!zox_valid(field)) {
        return;
    }
    input_field_refresh(world, field, field);
    zox_text_input_area = input_field_area(world, field);
    zox_text_input_wanted = 1;
    input_field_take_keyboard(world, 1);
}

// adds typed text to the focused field
void input_field_type(ecs* world, const char* typed) {
    if (!zox_valid(input_field_focus) || !typed[0]) {
        return;
    }
    char* value = input_field_value(world, input_field_focus);
    char text[input_submit_max_length + 1];
    snprintf(text, sizeof(text), "%s%s", value, typed);
    free(value);
    input_field_set_value(world, input_field_focus, text);
}

void input_field_backspace(ecs* world) {
    if (!zox_valid(input_field_focus)) {
        return;
    }
    char* value = input_field_value(world, input_field_focus);
    const int length = strlen(value);
    if (length) {
        value[length - 1] = 0;
    }
    input_field_set_value(world, input_field_focus, value);
    free(value);
}

void on_click_input_field(ecs* world, ClickEventData event) {
    input_field_set_focus(world, event.clicked);
}
