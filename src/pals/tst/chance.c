// tst: capture_chance, how likely a ball holds: easier hurt, harder by level, better by power, never nothing or sure
//  - and the wobbles a roll gives: all of them exactly as often as the chance, fewer the further it missed
//  - run: bash bsh/tst.sh capture_chance
byte zox_tst_capture_chance_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_capture_chance_check(ecs* world) {
    (void) world;
    for (float level = 0; level < 60; level += 7) {
        for (float health = 0; health < 0.95f; health += 0.1f) {
            zox_tst_check(capture_chance(health, level, 1) > capture_chance(health + 0.1f, level, 1) || capture_chance(health, level, 1) <= capture_chance_min,
                "level [%.0f]: no easier at [%.1f] health than a bit more", level, health);
            zox_tst_check(capture_chance(health, level, 1) >= capture_chance(health, level + 7, 1), "[%.1f] health: easier at a higher level", health);
            zox_tst_check(capture_chance(health, level, 2) >= capture_chance(health, level, 1), "a stronger ball is worse");
        }
    }
    zox_tst_check(capture_chance(1, 1, 1) < 0.1f, "a whole one's held [%.2f] of the time", capture_chance(1, 1, 1));
    zox_tst_check(capture_chance(0.1f, 1, 1) > 0.5f, "one nearly down's held only [%.2f] of the time", capture_chance(0.1f, 1, 1));
    zox_tst_check(capture_chance(1, 1000, 0.01f) >= capture_chance_min, "a throw has no chance at all");
    zox_tst_check(capture_chance(0, 0, 1000) <= capture_chance_max, "a throw is sure");
    zox_log("[tst] capture_chance: level 1 whole [%.2f] half [%.2f] nearly down [%.2f], level 16 [%.2f] [%.2f] [%.2f]",
        capture_chance(1, 1, 1), capture_chance(0.5f, 1, 1), capture_chance(0.1f, 1, 1),
        capture_chance(1, 16, 1), capture_chance(0.5f, 16, 1), capture_chance(0.1f, 16, 1));
    const float chance = 0.4f;
    int held = 0, last = zoxball_wobbles;
    for (int i = 0; i < 1000; i++) {
        const int holds = capture_holds(chance, (i + 0.5f) / 1000);
        held += holds == zoxball_wobbles;
        zox_tst_check(holds <= last, "roll [%i] missed by more yet held longer", i);
        last = holds;
    }
    zox_tst_check(held == 400, "it holds [%i] in 1000 at a chance of 400", held);
    zox_tst_check(last == 0, "the worst roll still held [%i] wobbles", last);
}
