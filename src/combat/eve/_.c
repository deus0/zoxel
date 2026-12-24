#include "death.c"
#include "hit.c"

void zox_events_combat(ecs* world) {
    // hit hooks
    zox_on_add(
        hit_camera_shake_event,
        [none] combat.JustHit,
        [none] players.PlayerCharacter,
    );
    zox_on_add(battle_over_event, [none] combat.BattleOver);
    // a character dies: it sounds its own death, not only its last hit's
    zox_on_add(death_sound_event, [none] core.Dead, [none] characters.Character);
    // cleaner - keep last, so every hook sees the tag
    zox_on_add(
        hit_cleanup_event,
        [none] combat.JustHit,
    );
}
