// a streamer moved, or streams its land again, this frame or the last
static inline byte zox_tst_stream_dirty(ecs* world, entity e) {
    return zox_has(e, StreamDirty) || zox_has(e, StreamUpdate);
}

#include "queue.c"
#include "frustum.c"
#include "cull_frame.c"
#include "end.c"
#include "streamer_margin.c"
