#include "eat.c"
#include "drink.c"

void zox_events_consumables(ecs* world) {
    zox_observer(on_eat_bite, EcsOnSet, [in] bones.SwingMark, [none] bones.Skeleton);
    zox_observer(on_drink_sip, EcsOnSet, [in] bones.SwingMark, [none] bones.Skeleton);
}
