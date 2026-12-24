zox_tag(Streamer);
zox_tag(StreamedChunk);
zoxc_byte(StreamerLevel);
zoxc_int2(StreamPosition2);
zoxc_int3(StreamPosition);
zox_tag(StreamLink);          // links a streamer to the terrain it streams
zoxc_dirty(Stream);     // a streamer moved a chunk, or its land streams again (a game start, a town placed)
zoxc_dirty(Stream2);    // it moved a chunk column
zoxc_int(StreamRow);    // the next row of columns its terrain queues (centre first), -1 none (src/terrains/voxel/sys/stream.c)
zoxc_int3(StreamSwept); // the StreamPosition its last sweep was from: a sweep starts when they differ
zoxc_byte(StreamerFar);  // chunk columns it streams round it when fewer than terrain_lod_far, 0 all of those
#define stream_swept_none ((int3) { INT32_MIN, INT32_MIN, INT32_MIN })
zoxc_function(StreamEndEvent, void, ecs*, const entity);
#include "queue.c"

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingNearRD);
zox_tag(SettingFarRD);
zox_tag(SettingVerticalRD);
zox_tag(SettingNoLods);
zox_tag(SettingNoFrustums);

void zox_components_streaming(ecs *world) {
    zoxd_tag(SettingNearRD);
    zoxd_tag(SettingFarRD);
    zoxd_tag(SettingVerticalRD);
    zoxd_tag(SettingNoLods);
    zoxd_tag(SettingNoFrustums);

    zoxd_tag(Streamer);
    zoxd_tag(StreamedChunk);
    zoxd_byte(StreamerLevel);
    zoxd_int2(StreamPosition2);
    zoxd_int3(StreamPosition);
    zoxd_nf_link(StreamLink);
    zoxd_dirty(Stream);
    zoxd_dirty(Stream2);
    zoxd_int(StreamRow);
    zoxd_int3(StreamSwept);
    zoxd_byte(StreamerFar);
    zoxd(StreamEndEvent);
    // Queue
    define_terrain_spawn_queue(world);
}
