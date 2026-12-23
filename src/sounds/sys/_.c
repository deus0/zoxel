#include "process.c"
#include "generate.c"
#include "graph_nodes.c"
#include "graph.c"
#include "preview.c"
#include "settings.c"
#include "mix.c"
#include "play.c"
#include "load.c"

void zox_systems_sounds(ecs *world) {
#ifdef zox_sdl
    zox_system(
        sound_file_load_system,
        zoxp_files,
        [in] saves.FolderPath,
        [none] sounds.SoundFile,
        [none] core.Loading,
    );
#endif
    zox_system(
        sound_process_system,
        zoxp_update,
        [in] SoundData,
        [in] SoundFrequency,
        [None] Sound,
        [none] ProcessSound
    );
    zox_system(
        sound_generate_system,
        zoxp_update,
        [in] InstrumentType,
        [in] SoundLength,
        [in] SoundFrequency,
        [out] SoundData,
        [out] SoundPeak,
        [out] SoundNote,
        [none] Sound,
        [none] GenerateSound
    );
    add_system_process_counter(world, zox_id(sound_generate_system));
    zox_system(
        instrument_generate_system,
        zoxp_update,
        [in] InstrumentType,
        [in] SoundFrequency,
        [in] SoundData,
        [out] SoundPeaks,
        [none] Sound,
        [none] GenerateInstrument
    );
    zox_system(
        instrument_graph_system,
        zoxp_update,
        [in] InstrumentType,
        [in] SoundFrequency,
        [in] SoundData,
        [out] SoundPeaks,
        [none] Sound,
        [none] GenerateInstrumentGraph
    );
    zox_on_add(
        sound_play_event,
        [in] SoundData,
        [in] ?SoundNote,
        [none] Sound,
        [none] core.Dirty
    );
    zox_on_add(
        sound_play_ref_event,
        [in] SoundDataRef,
        [none] Sound,
        [none] core.Dirty
    );
    // multi threaded, after the hierarchy's barrier (every source and the listener placed), in order (sys/mix.c)
    zox_system(
        sound_read_system,
        zoxp_billboards,
        [in] ?SoundData,
        [in] ?SoundDataRef,
        [in] ?SoundNote,
        [in] ?InstrumentType,
        [in] ?SoundLength,
        [in] ?SoundDelay,
        [out] ?SoundPosition,
        [out] SoundRead,
        [none] SoundPlaying
    );
    zox_system(
        sound_gain_system,
        zoxp_billboards,
        [in] SoundVolume,
        [in] ?SoundFade,
        [in] ?InstrumentType,
        [in] ?SoundPeak,
        [in] ?SoundPosition,
        [in] SoundRead,
        [out] SoundGain,
        [out] SoundStretch,
        [none] SoundPlaying
    );
    // after the matrices' barrier: every sound's stretch made
    zox_system(
        mixer_sum_system,
        zoxp_matrices,
        [in] MixerOutput,
        [out] MixerMuffle,
        [out] SoundStretch,
        [none] Mixer
    );
    // Sound gen takes longer;
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    sounds_settings_events(world);
}
