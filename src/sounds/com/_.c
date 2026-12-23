zox_tag(Sound);
zox_tag(SoundFile);
zoxc_byte(InstrumentType);
zox_tag(GenerateSound);        //! A state event for generating sounds
zox_tag(ProcessSound);
zoxc_float(SoundFrequency);     //! The frequency of the generated sound
zoxc_float(SoundVolume);         //! how loud it is, before its mixer's level (sfx or music)
zoxc_int(SoundFrequencyIndex);     //! The frequency of the generated sound
zoxc_double(SoundLength);       //! The length of a sound
zoxc_float3(SoundPosition);      //! where a 3D sound plays from, sounds without it play in the middle
zoxc_float(SoundDelay);         //! seconds it waits before playing (a jingle's notes)
zox_tag(SoundListener);         //! hears the 3D sounds (the game camera)
// realm sounds (doc/sounds.md): a sound entity of the realm, what a material sounds like when hit
zoxc(SoundEffectData, SoundEffect);
zox_tag(HitSoundLink);          // a block or character to its realm hit sound
zox_tag(BreakSoundLink);        // a block to its realm sound as it breaks apart, none: a chime
zox_tag(HitSoundVoiced);        // a body that grunts when hit (in its voice)
// instruments (pre/instrument.c): a holder of them, each its base sound a child, generated once
zox_tag(Instruments);
zox_tag(Instrument);
zox_tag(GenerateInstrument);    // a base sound to generate (instrument_generate_system)
zox_tag(GenerateInstrumentGraph);   // one its graph makes (NodeGraphLink: instrument_graph_system)
zox_tag(GenerateInstruments);  // a realm's instruments to make: its work
zox_tag(InstrumentLink);        // a generated sound to its instrument, made from its base sound
// sound graphs (ins/graph.c): each node makes a signal, out its "sound" output
zox_tag(SoundGraph);
zox_tag(InstrumentGraphLinks);  // the instruments' prefab to every graph an instrument has, each with its InstrumentType
zox_tag(OscillatorNode);        // a sine of "amplitude" at "harmonic" times the base's pitch, its "phase" in radians
zox_tag(SawNode);               // a saw, its pins the oscillator's, no harsh overtones (band limited)
zox_tag(PulseNode);             // a pulse, high for "pulse width" of its cycle, centred on 0
zox_tag(SoundNoiseNode);        // noise of "amplitude" by its "seed" and the sample's index, the same each run
zox_tag(EnvelopeNode);          // eases "from" one number "to" another, most of the way in "time" seconds, after "delay"
zox_tag(LowPassNode);           // its "sound" below its "cutoff" (times the base's pitch), louder there by its "resonance"
zox_tag(BandPassNode);          // its "sound" around its "cutoff", a narrower band the higher its "resonance"
zox_tag(WobbleNode);            // a slow sine of "amplitude" at "hertz", whatever the base's pitch
zox_tag(SoundMixNode);          // its a, b and c summed, times "amplitude"
zox_tag(SoundOutputNode);       // a sound graph's last node: its "sound" input is the sound
zox_tag(PinSound);
zox_tag(PinHarmonic);
zox_tag(PinAmplitude);
zox_tag(PinPhase);
zox_tag(PinPulseWidth);
zox_tag(PinFrom);
zox_tag(PinTo);
zox_tag(PinTime);
zox_tag(PinDelay);
zox_tag(PinCutoff);
zox_tag(PinResonance);
zox_tag(PinHertz);
#include "sound_data.c"
#include "sound_data_ref.c"
#include "mixer.c"

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingVolume);
zox_tag(SettingMusic);
zox_tag(SettingSfx);

void zox_components_sounds(ecs* world) {
    zoxd_tag(SoundFile);
    zoxd_tag(SettingVolume);
    zoxd_tag(SettingMusic);
    zoxd_tag(SettingSfx);

    zoxd_tag(Sound);
    zoxd_byte(InstrumentType);
    zoxd_tag_event(GenerateSound);
    zoxd_tag_event(ProcessSound);
    zoxd_double(SoundLength);
    zoxd_float3(SoundPosition);
    zoxd_float(SoundDelay);
    zoxd_tag(SoundListener);
    zoxd(SoundEffectData);
    zoxd_nf_link(HitSoundLink);
    zoxd_nf_link(BreakSoundLink);
    zoxd_tag(HitSoundVoiced);
    zoxd_tag(Instruments);
    zoxd_tag(Instrument);
    zoxd_tag_event(GenerateInstrument);
    zoxd_tag_event(GenerateInstrumentGraph);
    zoxd_tag_event(GenerateInstruments);
    zoxd_nf_link(InstrumentLink);
    zoxd_tag(SoundGraph);
    zoxd_nf_links(InstrumentGraphLinks);
    zoxd_tag(OscillatorNode);
    zoxd_tag(SawNode);
    zoxd_tag(PulseNode);
    zoxd_tag(SoundNoiseNode);
    zoxd_tag(EnvelopeNode);
    zoxd_tag(LowPassNode);
    zoxd_tag(BandPassNode);
    zoxd_tag(WobbleNode);
    zoxd_tag(SoundMixNode);
    zoxd_tag(SoundOutputNode);
    zoxd_tag(PinSound);
    zoxd_tag(PinHarmonic);
    zoxd_tag(PinAmplitude);
    zoxd_tag(PinPhase);
    zoxd_tag(PinPulseWidth);
    zoxd_tag(PinFrom);
    zoxd_tag(PinTo);
    zoxd_tag(PinTime);
    zoxd_tag(PinDelay);
    zoxd_tag(PinCutoff);
    zoxd_tag(PinResonance);
    zoxd_tag(PinHertz);
    zoxd_float(SoundFrequency);
    zoxd_float(SoundVolume);
    zoxd_int(SoundFrequencyIndex);
    zoxd(SoundDataRef);
    zoxd_dest(SoundData);
    zox_components_mixer(world);
}
