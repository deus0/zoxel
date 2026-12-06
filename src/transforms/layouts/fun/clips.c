const int4* get_layout_clip(ecs* world, entity e) {
    const LayoutClip* clip = zox_get(e, LayoutClip);
    return clip ? &clip->value : NULL;
}

int4 intersect_layout_clips(int4 a, int4 b) {
    return (int4) { int_max(a.x, b.x), int_min(a.y, b.y), int_max(a.z, b.z), int_min(a.w, b.w) };
}
