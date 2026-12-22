#include "stream_point.c"
#include "frustum.c"
#include "stream_end.c"
#include "settings.c"
zoxc_system_dirty(Stream);
zoxc_system_dirty(Stream2);

void zox_systems_streaming(ecs* world) {
    zoxd_system_dirty(Stream);
    zoxd_system_dirty(Stream2);
    zox_system(
        stream_position_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] streaming.StreamPosition,
        [out] streaming.StreamPosition2,
        [none] streaming.Streamer
    );
    zox_filter(
        frustum_cameras,
        [in] transforms3.Position3DBounds,
        [in] cameras.CameraPlanes,
        [none] streaming.Streamer
    );
    zox_filter(
        frustum_chunks,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] chunks3.VoxelNode,
        [none] streaming.StreamedChunk
    );
    chunk_frustum_queries[0] = frustum_cameras;
    chunk_frustum_queries[1] = frustum_chunks;
    // after this frame's camera planes (view_projection_matrix_system, cameras before streaming): culled by last
    //  frame's view, chunks turned to stayed hidden a frame (the flyby's holes on a turn). Main thread: with the
    //  cameras' run's other main thread systems, after their merge; multi threaded, each worker read the planes while
    //  the cameras' worker still wrote them (a box at the camera), chunks beside it hidden a frame (tst play_still)
    //  - immediate: its Invisible tags land as it sets them, this frame's draws see them (no merge before
    //    camera_render3_system; deferred, a chunk turned to drew a frame late)
    zox_system_immediate(
        chunk_frustum_system,
        zoxp_cameras,
        0
    );
    // add_system_process_counter(world, zox_id(chunk_frustum_system));
    // zox_set(zox_id(chunk_frustum_system), SystemDeltaMax, {  zox_lag_cutoff * 2 });
    // streams
    // main thread
    zox_system_1(
        stream_end_system,
        zoxp_spawn,
        [in] chunks3.ChunkLinks,
        [in] streaming.TerrainSpawnQueue,
        [in] StreamEndEvent,
        [none] core.Loading,
    );
    // Settings
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    streaming_settings_events(world);
}
