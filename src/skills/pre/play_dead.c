// play dead: its user lies still (PlayingDead) till it moves or uses it again (sys/play_dead.c, eve/play_dead.c)
entity spawn_prefab_play_dead(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("play_dead");
    zox_add(e, PlayDead);
    return e;
}
