// Link
#include "region_link.c"
// Streaming
#include "stream_start.c"
#include "stream_grow.c"
#include "stream_shrink.c"
// Stack
#include "stack_link.c"
#include "stack_trigger.c"

void zox_systems_tunks(ecs* world) {
    zox_observer(tunk_generated_event, EcsOnRemove, [in] tunks.Chunk3Stack, [none] tunks.Tunk, [none] core.Generating);
    zox_system(
        tunk_lod_pending_system,
        zoxp_update,
        [in] rendering.RenderDepth,
        [out] tunks.TunkLod,
        [none] tunks.Tunk,
        [none] tunks.TunkLodPending
    );
    zox_system(
        tunk2_death_system,
        zoxp_destroy,
        [in] rendering.RenderDistanceDirty,
        [in] rendering.RenderDistance,
        [in] tunks.TunkPosition,
        [in] tunks.Chunk3Stack,
        [none] streaming.StreamedChunk,
        [none] tunks.Tunk
    );
}
