#include "stream_point.c"
#include "frustum.c"
#include "stream_end.c"
#include "settings.c"

void zox_systems_streaming(ecs* world) {
    zox_system(
        stream_position_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] streaming.StreamPosition,
        [out] streaming.StreamPosition2,
        [out] streaming.StreamDirty,
        [out] streaming.StreamDirty2,
        [none] streaming.Streamer
    );
    zox_filter(
        frustum_cameras,
        [in] transforms3.Position3DBounds,
        [in] cameras.CameraPlanes,
        [none] streaming.Streamer
    );
    // after this frame's camera planes (view_projection_matrix_system, cameras before streaming): culled by last
    //  frame's view, chunks turned to stayed hidden a frame (the flyby's holes on a turn)
    zox_system_ctx(
        chunk_frustum_system,
        zoxp_cameras,
        frustum_cameras,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [in] chunks3.VoxelNode,
        [in] chunks3.ChunkEntities,
        [out] core.Invisible,
        [none] streaming.StreamedChunk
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
