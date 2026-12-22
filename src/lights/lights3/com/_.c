zox_tag(SunnyChunk);
zox_tag(BottomChunk);
zox_tag(GenerateChunkLight);     // a chunk's light to make once its voxels are (sys/generated.c): its work, counted last
zox_tag(GenerateChunkSunlit);    // a sunny chunk's mesh to wait on its sunlight, after its light: its work
zoxc_octree_basic(LightOctree, darklight);
zoxc_octree_basic(BlockLightOctree, darklight);  // blocks' light (dat/_.c), under the same LightLock

create_octree_optimizer(LightOctree, 0);
zoxc_byte(LightOctreeDepth);
zoxc_dirty(LightOctree);    // its light changed: a pass in its systems (dark, flood, beam, edit) adds LightOctreeDirty

zoxc_queue(SunlightQueue, SunlightUpdate, 1);
zoxc_queue(LightQueue, LightUpdate, 1);
zoxc_queue(DarkQueue, DarkUpdate, 1);
zoxc_queue_remove(SunlightQueue, SunlightUpdate);
zoxc_queue_remove(LightQueue, LightUpdate);
zoxc_queue_remove(DarkQueue, DarkUpdate);

void zox_components_lights3(ecs *world) {
    // NOTE: Sunny used in system filter
    zoxd_tag(SunnyChunk);
    // Property
    zoxd_nf_tag(BottomChunk);
    zoxd_tag_event(GenerateChunkLight);
    zoxd_tag_event(GenerateChunkSunlit);
    zoxd_octree(LightOctree); // zoxd_node
    zoxd_octree(BlockLightOctree);
    zoxd_byte(LightOctreeDepth);
    zoxd_dirty(LightOctree);
    zoxd_queue(SunlightQueue);
    zoxd_queue(LightQueue);
    zoxd_queue(DarkQueue);
}
