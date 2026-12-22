
byte audio_enabled = 0;
byte nosounds = 0;
#define sound_sample_rate 44100
#define sample_rate_f (float) sound_sample_rate
// seconds a sound has to start playing (none turn off sounds), then it lives until it has played
#define sound_play_death_delay 8
#include "debug.c"
#include "io.c"
#include "generate.c"
#include "volume.c"
#include "mixer.c"
