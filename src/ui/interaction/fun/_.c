#include "style.c"
void clear_hold_effect(ecs* world, entity e) {
    const entity effect = zox_has(e, HoldEffectLink) ? zox_getv(e, HoldEffectLink) : 0;
    if (!zox_valid(effect)) {
        return;
    }
    zox_setv(e, HoldEffectLink, 0);
    if (zox_has(effect, DestroyInFrame)) {
        return;
    }
    const entity parent = zox_get_parent(world, effect);
    iter children = zox_children(world, effect);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            if (zox_has(children.entities[i], DestroyInTime)) {
                zox_set_parent_non_fragment(world, children.entities[i], parent);
            }
        }
    }
    zox_add(effect, DestroyInFrame);
}

// a disabled interactable (greyed: ClickDisabled): no click, press, drag or gamepad step reaches it
static inline byte ui_disabled(ecs* world, entity e) {
    (void) world;
    return zox_valid(e) && zox_has(e, ClickDisabled) && zox_getv(e, ClickDisabled);
}

void on_element_clicked(
    ecs *world,
    entity player,
    entity e)
{
    if (!zox_valid(e) || !zox_has(e, Clickable)) {
        return;
    }
    if (zox_has(e, ClickDisabled) && zox_getv(e, ClickDisabled)) {
        return;
    }
    zox_add(e, Click);
    zox_setm(e, ClickState, zox_click_state_trigger_clicked);
    zox_setm(e, Clicker, player);
}

void on_element_released(
    ecs *world,
    entity player,
    entity e)
{
    if (!zox_valid(e) || !zox_has(e, Clickable)) {
        return;
    }
    zox_setm(e, ClickState, zox_click_state_trigger_released);
    zox_setm(e, Clicker, player);
}

static inline byte touch_tap_clicks(ecs* world, entity player, entity e) {
    return zox_has(e, ClickOnTap) &&
        (!zox_has(player, PlayerState) || zox_getv(player, PlayerState) == zox_player_state_playing);
}

static inline byte touch_hold_input(ecs* world, entity player, entity e) {
    return zox_valid(e) && zox_has(e, HoldToClick) && zox_valid(player) &&
        (zox_getv(player, DeviceMode) == zox_device_mode_touchscreen || zox_dbg_touch_with_mouse);
}

// A pointer, key or button went down on an element
//  - elements click when released on (on_element_press_released), so a press can be cancelled
//      by moving off it, unless they're ClickOnPress (touch controls, item slots)
//  - dragging starts on press, in the click systems
void on_element_pressed(
    ecs *world,
    entity player,
    entity e)
{
    if (!zox_valid(e) || !zox_has(e, Clickable)) {
        return;
    }
    if (zox_has(e, ClickDisabled) && zox_getv(e, ClickDisabled)) {
        return;
    }
    zox_setv(e, Clicker, player);
    zox_add(e, Press);
    zox_remove(e, HoldCompleted);
    if (touch_hold_input(world, player, e)) {
        if (touch_tap_clicks(world, player, e)) {
            return;
        }
        zox_setv(e, HoldTime, 0);
        zox_add(e, Holding);
    } else if (zox_has(e, ClickOnPress)) {
        on_element_clicked(world, player, e);
    }
}

// The right button went down on an element, it right clicks on press (i.e. item slots)
void on_element_right_pressed(
    ecs *world,
    entity player,
    entity e)
{
    if (!zox_valid(e) || !zox_has(e, Clickable)) {
        return;
    }
    if (zox_has(e, ClickDisabled) && zox_getv(e, ClickDisabled)) {
        return;
    }
    zox_add(e, RightClick);
    zox_setm(e, Clicker, player);
}

// Released on the same element it was pressed on, this is the click
void on_element_press_released(
    ecs *world,
    entity player,
    entity e)
{
    if (!zox_valid(e)) {
        return;
    }
    if (touch_hold_input(world, player, e)) {
        if (zox_has(e, Holding)) {
            zox_remove(e, Holding);
        }
        if (touch_tap_clicks(world, player, e)) {
            on_element_clicked(world, player, e);
        }
    } else if (zox_valid(e) && !zox_has(e, ClickOnPress)) {
        on_element_clicked(world, player, e);
    }
    zox_remove(e, HoldCompleted);
    on_element_released(world, player, e);
}

void set_raycast_target_children(
    ecs *world,
    entity e,
    entity target)
{
    if (!zox_valid(e)) {
        return;
    }
    if (zox_has(e, Target)) {
        entity last_target = zox_getv(e, Target);
        if (zox_valid(last_target)) {
            zox_remove(last_target, Holding);
        }
        if (zox_valid(last_target) &&
            zox_has(last_target, Selectable))
        {
            zox_setm(last_target, SelectState, zox_state_deselect_trigger);
            zox_add(last_target, Deselect);
        }
        zox_setm(e, Target, target);
        if (zox_valid(target) &&
            zox_has(target, Selectable)
        ) {
            zox_setm(target, SelectState, zox_state_select_trigger);
            zox_add(target, TriggerSelect);
        }
    }
    entity children[layouts2_children_capacity];
    uint count = zox_get_children(
        world,
        e,
        children,
        layouts2_children_capacity);
    for (uint i = 0; i < count; i++) {
        entity child = children[i];
        set_raycast_target_children(
            world,
            child,
            target);
    }
}

void raycaster_select_element(
    ecs *world,
    entity raycaster,
    entity element)
{
    set_raycast_target_children(
        world,
        raycaster,
        element);
}


void set_element_dragged(
    ecs *world,
    entity dragger,
    entity e,
    byte drag_mode)
{
    if (ui_disabled(world, e)) {
        return;     // greyed: not dragged (a disabled slider's handle), as it isn't clicked
    }
    DraggableState* state = zox_getm(e, DraggableState);
    if (!state->value) {
        state->value = drag_mode;
        zox_link(world, e, DraggerLink, dragger);
        if (is_log_dragging) {
            zox_log("Dragging Started!");
        }
    }
}

// The drag mode the player's device drags UI with: mouse, finger or none
static inline byte player_drag_mode(ecs* world, entity player) {
    byte dmode = zox_getv(player, DeviceMode);
    if (dmode == zox_device_mode_keyboardmouse) {
        return zox_drag_mode_mouse;
    } else if (dmode == zox_device_mode_touchscreen) {
        return zox_drag_mode_finger;
    }
    return zox_drag_mode_none;
}

// A press went down on an element: it becomes the clicked element
// and, when it can be dragged, the drag starts
void element_press(
    ecs *world,
    entity player,
    entity* clicking,
    entity target,
    byte drag_mode)
{
    *clicking = target;
    on_element_pressed(world, player, target);
    if (zox_valid(target) && zox_has(target, Dragable)) {
        set_element_dragged(world, player, target, drag_mode);
    }
}

// A release went down on an element
// returns whether it was on the clicked element (the click)
byte element_release(
    ecs *world,
    entity player,
    entity* clicking,
    entity target)
{
    byte matched = target == *clicking;
    if (matched) {
        on_element_press_released(world, player, target);
    }
    *clicking = 0;
    return matched;
}
