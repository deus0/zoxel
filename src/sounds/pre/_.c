entity prefab_sound;
entity prefab_sound_generated;
entity prefab_realm_sound;
entity prefab_instruments;
entity prefab_instrument;
entity prefab_instrument_sound;
#include "mixer.c"
#include "sound.c"
#include "sound_filepath.c"
#include "sound_file_instance.c"
#include "instrument.c"
#include "sound_generated.c"
#include "realm_sound.c"
entity prefab_sound_filepath;

void spawn_prefabs_sounds(ecs *world) {
    prefab_sound_filepath = spawn_prefab_sound_filepath(world);
    prefab_mixer = spawn_prefab_mixer(world);
    spawn_mixers(world);
    prefab_sound = spawn_prefab_sound(world);
    prefab_sound_generated = spawn_prefab_generated_sound(world, prefab_sound);
    prefab_realm_sound = spawn_prefab_realm_sound(world);
    prefab_instruments = spawn_prefab_instruments(world);
    prefab_instrument = spawn_prefab_instrument(world);
    prefab_instrument_sound = spawn_prefab_instrument_sound(world);
}