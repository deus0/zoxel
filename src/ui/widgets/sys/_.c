#include "drag.c"
#include "bar.c"
#include "elementbar3.c"
#include "scrolling.c"
#include "pan.c"
#include "slide_event.c"
#include "toggle_event.c"
#include "toggle_state.c"
#include "scrollbar_handle.c"
#include "list_render_dirty.c"
#include "input.c"
#include "shine.c"
#include "lit.c"

void zox_systems_widgets(ecs *world) {
    zox_system(
        frame_lit_system,
        zoxp_update,
        [in] interactions.ActiveState,
        [in] ui.ElementFillColor,
        [in] ui.ElementOutlineColor,
        [out] rendering.FillColor,
        [out] rendering.OutlineColor,
        [none] widgets.LitFrame
    );
    zox_system_1(icon_shine_system, zoxp_spawn, [none] widgets.Icon, [none] widgets.IconOn);
    zox_system_1(icon_shine_end_system, zoxp_spawn, [none] widgets.IconShine);
    // main thread (with the others in zoxp_spawn): it sets texts and the app's text input
    zox_system_1(
        input_field_system,
        zoxp_spawn,
        [none] inputs.Keyboard,
    );
    zox_system(
        element_drag_system,
        zoxp_update,
        [in] interactions.DraggableState,
        [in] interactions.DraggingDelta,
        // [in] interactions.DraggedLink
    );
    zox_system(
        scrollbar_system,
        zoxp_update,
        [in] interactions.DraggableState,
        [in] layouts.LayoutPosition,
        [in] layouts.LayoutSize,
        [none] widgets.ScrollbarHandle
    );
    zox_filter(
        scrollview_query,
        [in] transforms2.Position2,
        [in] layouts.LayoutSize,
        [none] widgets.Scrollview,
    );
    zox_system_ctx(
        scrollview_wheel_system,
        zoxp_update,
        scrollview_query,
        [in] inputs.ZeviceWheel,
        [in] inputs.ZevicePointerPosition,
        [in] core.Target,
        [none] !core.Disabled,
    );
    zox_system(
        scrollview_stick_system,
        zoxp_update,
        [in] core.Target,
        [none] inputs.ZevicePointer,
        [none] !core.Disabled,
    );
    zox_filter(
        pan_view_query,
        [in] transforms2.Position2,
        [in] layouts.LayoutSize,
        [none] widgets.ListPannable,
    );
    zox_system_ctx(
        pan_view_input_system,
        zoxp_update,
        pan_view_query,
        [in] inputs.ZevicePointerRight,
        [in] inputs.ZevicePointerPosition,
        [in] inputs.ZevicePointerDelta,
        [in] inputs.ZeviceWheel,
        [in] core.Target,
        [none] !core.Disabled,
    );
    zox_system(
        pan_grid_system,
        zoxp_update,
        [out] widgets.PanGridPeriod,
        [out] layouts.LayoutPosition,
        [out] layouts.LayoutSize,
        [out] rendering.TextureSize,
        [out] textures.TextureData,
    );
    zox_system(
        scale_to_fit_system,
        zoxp_update,
        [in] layouts.LayoutSize,
        [in] widgets.PanBase,
        [none] widgets.ScaleToFit,
        [none] layouts.LayoutSizeUpdate,
    );
    zox_system(
        scrollbar_track_press_system,
        zoxp_update,
        [in] inputs.ZevicePointer,
        [in] inputs.ZevicePointerPosition,
        [in] core.Target,
        [in] interactions.ClickingEntity,
        [none] !core.Disabled,
    );
    // make elements visible/invisible within list
    zox_system(
        list_render_dirty_system,
        zoxp_update,
        [in] containers.ListStart,
        [in] containers.ListVisible,
        [none] containers.ListPositionUpdate,
    );
    zox_on_add(hold_start_event, [none] interactions.Holding, [none] !interactions.SilentHold);
    zox_observer(hold_end_event, EcsOnRemove, [none] interactions.Holding);
    zox_on_add(fold_arrow_added_event, [none] widgets.FoldArrow);
    zox_on_add(virtual_list_slot_event, [none] widgets.ListSlot, [none] core.Dirty);
    // resize handle when list dirty
    zox_on_add(
        scrollbar_handle_event,
        [in] containers.ListVisible,
        [in] containers.ListStart,
        [none] containers.ListDirty,
    );
    zox_system(
        elementbar_system,
        zoxp_update,
        [in] layouts.LayoutSize,
        [in] ui.BarLevel,
        [none] Elementbar
    );
    zox_system(
        slide_event_system,
        zoxp_update,
        [in] interactions.SlideEvent,
        [in] widgets.SlideBounds,
        [in] interactions.DraggableState,
        [in] layouts.LayoutConstraints,
        [in] layouts.LayoutPosition
    );
    // Main Thread needed due to nature of options
    zox_on_add(
        toggle_event_event,
        //[in] interactions.ClickState,
        [in] interactions.Clicker,
        [in] interactions.ToggleEvent,
        [out] interactions.ActiveState,
        [none] interactions.Click,
        [none] widgets.Toggle
    );
    /*zox_system(
        toggle_state_system,
        zoxp_update,
        [in] widgets.ToggleState,
        [in] widgets.ToggleStateDirty,
        [in] ui.ElementOutlineColor,
        [out] rendering.OutlineColor,
        // [out] rendering.Brightness,
        [none] Toggle
    );*/
}
