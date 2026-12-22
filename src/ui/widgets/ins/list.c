static inline int2 calculate_header_size(
    byte length,
    byte font_size,
    byte2 padding)
{
    return (int2) {
        length * font_size + padding.x * 2,
        font_size + padding.y * 2
    };
}

// a list of rows (SpawnList), its rows' entities into elements if given
// TODO: Set scrollbar visible/invisible based on list count
// TODO: spawn list panel, and scrollbar as children of list entity
entity spawn_list(
    ecs *world,
    entity prefab,
    entity parent,
    int2 position,
    int2 size,
    float2 anchor,
    SpawnList list_data,
    byte alignment,
    entity* elements)
{
    byte slider_handle_width = 16 * ui_scale;
    zox_instance(ui_prefab_for(world, prefab, parent));     // its 3D twin under a 3D parent
    zox_name("list");
    zox_set_parent(world, e, parent);
    ui_layer3_set(world, e, parent);
    zox_setv(e, LayoutPosition, position);
    zox_setv(e, LayoutSize, size);
    zox_setv(e, Anchor, anchor);
    zox_setv(e, ListAlignment, alignment);
    zox_setv(e, ListVisible, list_data.visible_count);
    zox_setv(e, ListMargins, list_data.margins);
    zox_setv(e, ListPadding, list_data.padding);
    zox_setv(e, TextPadding, list_data.button_padding);
    // now spawn elements to fit our window
    for (int i = 0; i < list_data.count; i++) {
        SpawnListElement child_data = list_data.elements[i];
        const entity kind = child_data.disabled ? zox_id(ButtonDisabled) : zox_id(Button);    // its style
        entity child = 0;
        if (child_data.type == list_element_type_button || child_data.type == list_element_type_input ||
            child_data.type == list_element_type_label) {
            const entity2 button = spawn_button(
                world,
                child_data.type == list_element_type_label ? prefab_clickable : prefab_button,
                e,
                child_data.text,
                int2_zero,
                int2_zero,
                float2_half,
                zox_alignment_centre,
                list_data.font_size,
                list_data.button_padding,
                style_fill(world, kind),
                style_outline(world, kind),
                style_font(world, kind),
                style_font_outline(world, kind));
            child = button.x;
            if (child_data.on_click.value) {
                zox_setv(child, ClickEvent, child_data.on_click.value);
            }
            zox_add(child, TextLabel);
            if (child_data.type == list_element_type_input) {
                zox_add(child, TextInput);
                zox_setv(child, ClickEvent, &on_click_input_field);
                // it fits what's typed: sized to it, its font smaller past the list's width (a long name ran off
                //  the screen)
                zox_add(button.y, TextFit);
                zox_add(button.y, TextFitParent);
                zox_setv(button.y, TextFitFontSize, list_data.font_size);
                zox_setv(button.y, TextFitWidth, size.x - list_data.margins.x * 2);
            }
            if (child_data.save_path) {
                FolderPath path = { };
                size_t len = strlen(child_data.save_path);
                if (len >= 512) {
                    len = 512 - 1;
                }
                memcpy(path.value, child_data.save_path, len);
                path.value[len] = '\0';
                zox_set_ptr(child, FolderPath, path);
                free(child_data.save_path);
            }
        } else if (child_data.type == list_element_type_slider) {
            const int2 slider_size = { size.x - list_data.margins.x * 2 - list_data.slider_padding,
                list_data.slider_height };
            const entity2 e2 = spawn_slider(world, prefab_slider, prefab_handle, e, child_data.text, int2_zero,
                slider_size, float2_half, child_data.value, child_data.value_bounds, slider_handle_width,
                style_fill(world, kind), style_outline(world, kind), list_data.font_size, style_font(world, kind),
                style_font_outline(world, kind));
            if (child_data.on_slide.value) {
                zox_setv(e2.y, SlideEvent, child_data.on_slide.value);
            }
            child = e2.x;
            // disabled: greyed, its bar and handle unclickable (no drag), a gamepad doesn't step it (ui_disabled)
            if (child_data.disabled) {
                zox_setv(e2.x, ClickDisabled, 1);
                zox_setv(e2.y, ClickDisabled, 1);
            }
        } else if (child_data.type == list_element_type_toggle) {
            const entity toggle = spawn_toggle(world, prefab_button, e, child_data.text, int2_zero, int2_zero,
                float2_half, list_data.font_size, list_data.button_padding, style_fill(world, kind),
                style_outline(world, kind), style_font(world, kind), style_font_outline(world, kind), child_data.value);
            if (child_data.on_toggle.value) {
                zox_setv(toggle, ToggleEvent, child_data.on_toggle.value);
            }
            zox_setv(toggle, OptionLabel, child_data.text);
            if (child_data.disabled) {
                zox_setv(toggle, ClickDisabled, 1);
            }
            child = toggle;
        }
        if (child && child_data.tooltip) {
            zox_add_tooltip_text(world, child, child_data.tooltip);
        }
        if (child) {
            link_element_style(world, child, kind);
            zox_setv(child, ChildIndex, i);
            zox_set_parent_non_fragment(world, child, e);
        } else {
            zox_loge("No child at [%i] in spawn_list", i);
        }
        if (elements) {
            elements[i] = child;
        }
    }
    return e;
}
