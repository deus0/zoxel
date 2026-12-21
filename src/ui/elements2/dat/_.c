#define list_element_type_button 0
#define list_element_type_slider 1
#define list_element_type_toggle 2
#define list_element_type_label 4     // a button the navigator passes over (prefab_clickable)
#define list_element_type_input 3     // an input field, text its starting value (fun/input.c)

typedef struct {
    byte type;
    const char* text;
    const char* tooltip;     // shown hovering it
    byte disabled;           // greyed, can't be clicked (its tooltip still shows), i.e. an unsupported setting
    char* save_path;
    // sliders
    float value;
    float2 value_bounds;
    // todo: consolidate ui events using void*
    ClickEvent on_click;
    ToggleEvent on_toggle;
    SlideEvent on_slide;
} SpawnListElement;

// for only the button
typedef struct {
    SpawnListElement* elements;
    int count;
    int visible_count;
    byte font_size;
    color fill;
    color outline;
    // list spacing
    byte2 button_padding;
    byte2 padding;
    byte2 margins;
    // slider
    int slider_height; // = 64; // now we doing labels
    int slider_padding; // = 64;
} SpawnList;
