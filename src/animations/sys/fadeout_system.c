// a simple alpha animation
/*void zox_prefab_add_animation_event(ecs *world, entity e, float length) {
    zox_set(e, FadeOutTime, { length });
    zox_set(e, Alpha, { 1 });
    zox_set(e, AnimationStart, { 0 });
}*/

// its fade's progress, 0 to 1: with a life (DestroyInTime), over its last FadeOutTime seconds, by the life's own
//  countdown (the frame's capped delta), so it can't fade before it's drawn at a low fps; else from AnimationStart
static inline double fadeout_progress(double time, double start, double length, const DestroyInTime* life) {
    const double elapsed = life && life->value > 0 ? length - life->value : time - start;
    return elapsed <= 0 ? 0 : elapsed >= length ? 1 : elapsed / length;
}

void fadeout_system(iter* it) {
    zox_sys_on_begin();
    double time = zox_current_time;
    zox_sys_begin();
    zox_sys_in(FadeOutTime);
    zox_sys_in(AnimationStart);
    zox_sys_in(DestroyInTime);
    zox_sys_out(Alpha);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(FadeOutTime, fadeOutEvent);
        zox_sys_i(AnimationStart, animationStart);
        zox_sys_o(Alpha, alpha);
        const DestroyInTime* life = DestroyInTime_ ? &DestroyInTime_[i] : NULL;
        const double t = fadeout_progress(time, animationStart->value, fadeOutEvent->value, life);
        // smoothstep: holds, then fades, then settles out (a straight line looked abrupt at both ends)
        alpha->value = 1 - zox_ease((byte) zox_ease_in_out, (float) t);
    }
    zox_sys_on_end();
} zoxd_system(fadeout_system);


    /*
    zox_sys_in(AnimationState, animationTypes, 1)
    zox_sys_in(AnimationStart, animationStarts, 2)
    zox_sys_in(AnimationLength, animationLengths, 3)
    zox_sys_in(AnimationDelay, animationDelays, 4)
    zox_sys_out(Alpha, alphas, 5)
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(AnimationState, animationTypes, animationType)
        if (animationType->value != zox_animation_fadeout) continue;
        zox_sys_i(AnimationStart, animationStarts, animationStart)
        zox_sys_i(AnimationLength, animationLengths, animationLength)
        zox_sys_i(AnimationDelay, animationDelays, animationDelay)
        zox_sys_o(Alpha, alphas, alpha)
        double animation_time = (time - (animationStart->value + animationDelay->value)) / animationLength->value;
        if (animation_time < 0) animation_time = 0;
        else if (animation_time > 1) animation_time = 1;
        alpha->value = float_lerp(1, 0, animation_time);
    }*/
