// a 3D dialogue (on 3D huds, a headset's) sits fixed over its speaker's head, facing the player (a canvas3's
//  billboard), not ahead of the view: there it orbited as the head turned and its buttons were hard to point at (Quest
//  play test); the speaker's name label and marker rise over it while it's open, back down after (doc/design/vr.md)

// the speaker's name label and marker (UITrail, over its head) raised by rise, or lowered
static inline void dialogue3_labels_rise(ecs* world, entity speaker, float rise) {
    if (!zox_valid(speaker)) {
        return;
    }
    const entity labels[] = { zox_get_link(world, speaker, NameLabelLink), zox_get_link(world, speaker, MarkerLink) };
    for (int i = 0; i < 2; i++) {
        if (zox_valid(labels[i]) && zox_has(labels[i], UITrail)) {
            zox_setv(labels[i], UITrail, float3_add(zox_getv(labels[i], UITrail), ((float3) { 0, rise, 0 })));
        }
    }
}

// how far its labels rise: past the dialogue, its gap over the head and its height as placed (its UITrail its middle's:
//  the gap and half its height; it may resize after, as its lines change)
static inline float dialogue3_rise(ecs* world, entity window) {
    return 2 * zox_getv(window, UITrail).y - dialogue3_above;
}

// a dialogue window spawned on 3D huds (ahead of its camera, following it: ui_window3_pose), after its links land (its
//  spawn's are deferred, a link of many: delay_event from dialogue_begin_system): over the speaker instead
void dialogue3_place(ecs* world, entity window) {
    const entity speaker = zox_valid(window) ? get_speaker_b(world, zox_get_link(world, window, DialogueProcess)) : 0;
    if (!zox_valid(speaker) || !zox_has(window, Canvas3) || !zox_has(speaker, Bounds3D)) {
        return;
    }
    zox_unlink_all(world, window, FollowTargetLink);
    zox_link(world, window, FollowTargetLink, speaker);
    zox_setv(window, FollowOffset, float3_zero);
    zox_set(window, UITrail, { (float3) { 0, dialogue3_above + zox_getv(window, Scale1) / 2, 0 } });
    dialogue3_labels_rise(world, speaker, dialogue3_above + zox_getv(window, Scale1));
}

// its window gone: the speaker's labels back down
void dialogue3_removed(ecs* world, entity window) {
    if (zox_has(window, Canvas3) && zox_has(window, UITrail)) {
        dialogue3_labels_rise(world, zox_get_link(world, window, FollowTargetLink), -dialogue3_rise(world, window));
    }
}
