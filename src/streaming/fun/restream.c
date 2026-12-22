// a streamer's land streamed again from where it is (a game start, a town placed, a setting): its next sweep starts
//  (StreamSwept, terrains/voxel/sys/stream.c), and what follows it moving runs (StreamDirty)
void streamer_restream(ecs* world, entity e) {
    zox_setv(e, StreamSwept, stream_swept_none);
    zox_add(e, StreamDirty);
}
