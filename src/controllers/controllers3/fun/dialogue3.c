// a 3D dialogue (on 3D huds, a headset's) sits fixed over its speaker's head, facing the player (a canvas3's
//  billboard), not ahead of the view: there it orbited as the head turned and its buttons were hard to point at (Quest
//  play test); the speaker's other uis rise over it while it's open, back down after (trail_stack_height) (doc/design/vr.md)

// a dialogue window spawned on 3D huds (ahead of its camera, following it: ui_window3_pose), after its links land (its
//  spawn's are deferred: delay_event from dialogue_begin_system): over the speaker instead, linking replaces its camera
void dialogue3_place(ecs* world, entity window) {
    const entity speaker = zox_valid(window) ? get_speaker_b(world, zox_get_link(world, window, DialogueProcess)) : 0;
    if (!zox_valid(speaker) || !zox_has(window, Canvas3) || !zox_has(speaker, Bounds3D)) {
        return;
    }
    zox_link(world, window, FollowTargetLink, speaker);
    zox_setv(window, FollowOffset, float3_zero);
    zox_set(window, UITrail, { float3_zero });
    zox_setv(window, TrailStack, overhead_dialogue);
}
