// mixing: how much is made ready, how changes ease, doppler
#define mixer_ahead_ms 250              // made ready past what the device played: over the slowest frames, a world loading
#define mixer_ahead_frames (mixer_ahead_ms * sound_sample_rate / 1000u)
#define mixer_ease_frames 1024          // speed, gains and levels ease to their newest over this (23ms)
#define mixer_fade_frames 256           // run dry: fades out, and back in once there are samples again
#define mixer_sounds_max 64             // playing in one mixer, over it the closest to finishing make way
float doppler_strength = 1;             // 0 none, 1 as in air
const float doppler_sound_speed = 343;  // metres a second
const float doppler_speed_min = 0.7f;   // how slow and fast it may read a sound
const float doppler_speed_max = 1.4f;
const float doppler_teleport_speed = 60;    // moved faster than this in a frame: a teleport, no doppler
