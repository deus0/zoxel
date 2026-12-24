// tst: death_sound, a dead character makes a sound of its own (death_sound_event)
//  - a bare character with a place: one sound when Dead lands, another two frames on for the next one
//  - a bare thing with no Character: Dead makes no sound for it
//  - run: bash bsh/tst.sh death_sound
static entity zox_tst_death_body;
static int zox_tst_death_step;
static int zox_tst_death_sounds;
static const float3 zox_tst_death_place = { 0, 1, 0 };

static byte zox_tst_death_sound_ready(ecs* world) {
    switch (zox_tst_death_step++) {
        case 0: {
            zox_tst_death_sounds = zox_count_types(SoundVolume);
            const entity e = zox_tst_death_body = zox_new();
            zox_add(e, Character);
            zox_setv(e, Position3D, zox_tst_death_place);
            zox_add(e, Dead);
            return 0;
        }
        case 1:
            zox_tst_check(zox_count_types(SoundVolume) == zox_tst_death_sounds + 1, "a dead character made [%i] sounds, not one",
                zox_count_types(SoundVolume) - zox_tst_death_sounds);
            zox_add(zox_new(), Dead);
            return 0;
        case 2: {
            zox_tst_check(zox_count_types(SoundVolume) == zox_tst_death_sounds + 1, "a thing with no character made a death sound");
            const entity e = zox_new();
            zox_add(e, Character);
            zox_setv(e, Position3D, zox_tst_death_place);
            zox_add(e, Dead);
            return 0;
        }
        case 3:
            return zox_count_types(SoundVolume) == zox_tst_death_sounds + 2;
        default:
            return 1;
    }
}

static void zox_tst_death_sound_check(ecs* world) {
    zox_tst_check(zox_count_types(SoundVolume) == zox_tst_death_sounds + 2, "the second death made no sound");
    zox_tst_check(zox_valid(zox_tst_death_body), "the dead body went away");
}
