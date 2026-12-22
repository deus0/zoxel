#include "mesh.c"
#include "resize.c"

void zox_systems_canvas2(ecs* world) {
    zox_system(
        canvas_resize_system,
        zoxp_update,
        [in] cameras.ScreenToCanvas,
        [out] layouts.LayoutPosition,
        [out] layouts.LayoutSize,
        [none] layouts.Canvas
    );
    zox_system(
        layout_mesh_begin_system,
        zoxp_initialize,
        [in] layouts.LayoutSize,
        [in] layouts.MeshAlignment,
        [out] rendering.MeshVertices2D,
        [none] core.Initialize,
    );
    // in zoxp_locals, the frame its size changes: its position changes then (layout_system), and its mesh is uploaded
    //  before it's drawn (rendering2's uploads, zoxp_render); a frame later its kept edges were drawn off by half the
    //  change, a window resized by the mouse wobbled (tst window_resize_frames). Its size is set by zoxp_update.
    zox_system(
        layout_mesh_update_system,
        zoxp_locals,
        [in] layouts.LayoutSize,
        [in] layouts.MeshAlignment,
        [out] rendering.MeshVertices2D,
        [none] layouts.LayoutSizeDirty,
    );
}
