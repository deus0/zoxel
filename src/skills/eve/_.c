#include "melee_hit.c"
#include "play_dead.c"

void zox_events_skills(ecs* world) {
    zox_observer(on_melee_hit, EcsOnSet, [in] bones.SwingMark, [none] bones.Skeleton);
    zox_on_add(on_playing_dead, [none] skills.PlayingDead);
    zox_observer(on_stopped_playing_dead, EcsOnRemove, [none] skills.PlayingDead);
}
