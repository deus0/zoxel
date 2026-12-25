// the ball
#define zoxball_radius 0.09f        // about a hand across, seen in flight
#define zoxball_held 0.085f         // in the hand, this wide: small enough to see past, first person
#define zoxball_speed 11.0f         // metres a second along the ground
#define zoxball_range 22.0f         // how far off it's aimed
#define zoxball_gravity 9.0f        // its arc's: seen to rise and drop over a few metres
#define zoxball_bounce 0.42f
#define zoxball_aim_assist 0.35f    // this close to a body the aim is on it
#define zoxball_hit_margin 0.12f    // and the ball catches this far round one
#define zoxball_swing 0.5f          // the throw's length, it leaves the hand at the swing's mark
#define zoxball_hand_time 0.6f      // the hand's empty this long from the swing's start, then the stack's next is in it
#define zoxball_hit_speed 2.0f      // slower than this it only rolls into things
#define zoxball_miss_time 1.6f      // lies this long after a miss, then fizzles

// the catch, seconds from its hit
#define zoxball_recoil_time 0.24f   // springs back off it, up, opening
#define zoxball_draw_start 0.26f    // the body drawn in
#define zoxball_draw_end 0.84f
#define zoxball_shut_end 0.95f      // the lid snapped shut on it
#define zoxball_drop_time 1.12f     // hangs a moment, then falls
#define zoxball_recoil_back 0.5f
#define zoxball_recoil_up 0.4f

// deciding, seconds from when it settles
#define zoxball_wobbles 3           // held through this many it's caught
#define zoxball_wobble_wait 0.45f
#define zoxball_wobble_beat 0.95f
#define zoxball_wobble_length 0.55f
#define zoxball_wobble_angle 0.5f   // radians, over on its side and back
#define zoxball_strain_time 0.38f   // shuddering before it bursts

#define zoxball_seal_time 1.4f      // it's seen caught this long before it can be picked up
#define zoxball_collect_distance 1.3f
#define zoxball_collect_time 0.45f
#define zoxball_free_time 30.0f     // left lying it opens by itself, and who's in it goes free
#define zoxball_free_warn 4.0f      // shaking harder and harder for the last of it
#define pal_release_time 0.42f      // a body out of a ball to its place

// a pal out
byte pal_limit = 2;                 // how many at once (a setting: Active Pals), an owner's PalLimit over it
const byte2 pal_limit_bounds = { 1, 6 };
#define pal_out_distance 1.6f       // comes out this far off
#define pal_recall_time 0.5f
// thrown out from the action bar, and beamed back in
#define pal_use_wait 0.8            // seconds between uses; held down it's one use
#define pal_ball_bounce_back 1.6f   // off who it hits, metres a second
#define pal_ball_bounce_up 1.8f
#define pal_ball_settle 0.7f        // rolls this long at most before it opens
#define pal_ball_open_time 0.15f
#define pal_ball_gone_time 0.9f     // from opening, then it's gone
#define pal_beam_wait 0.3f          // held out opening, then the beam
#define pal_beam_shut 0.12f
#define pal_beam_width 0.035f       // metres round its middle, its lines spread over it
#define pal_beam_lines 7
#define pal_beam_hand_time (pal_beam_wait + pal_recall_time + 0.1f + pal_beam_end)    // the held ball's hidden for it
#define pal_beam_end 0.4f           // the shut ball's seen this long
#define pal_follow_distance 1.7f    // its place by its owner
#define pal_speed_run 9.0f          // catching up
#define pal_lost_distance 16.0f     // further off than this it's fetched to them
#define pal_stuck_time 2.5f
#define pal_guard_distance 12.0f    // foes this near its owner are its business
#define pal_faint_rest 30.0         // seconds it can't come out after fainting
#define pal_rest_rate 0.02f         // of its health back a second in its ball

// how a body's caught: capture_chance (fun/chance.c)
#define capture_chance_whole 0.06f  // at full health a plain ball hardly ever holds
#define capture_chance_hurt 0.72f   // all but down
#define capture_hurt_curve 1.5f     // over 1 the first hurts count less, the last most
#define capture_level_weight 0.06f  // a level makes it this much harder
#define capture_chance_min 0.02f
#define capture_chance_max 0.97f

#define pal_icon_size 32            // pixels
#define pal_icon_body ((pal_icon_size - 2) * 2)  // a body's voxels down it, two a pixel, an outline round them: its feet are out of it
#define pal_icon_glow 150           // behind it, its ball's colour this strong

const color zoxball_kind_color = { 64, 214, 200, 255 };     // the plain ball's, what a pal with none known comes and goes in
const color zoxball_caught_color = { 255, 214, 90, 255 };
const color zoxball_burst_color = { 255, 92, 70, 255 };

// its sounds
const SoundEffect zoxball_sound_hit = { "zoxball hit", instrument_knock, 52, 55, 0.14f, 0.16f, 2.6f, 2.8f };
const SoundEffect zoxball_sound_open = { "zoxball open", instrument_ethereal, 57, 60, 0.35f, 0.4f, 2.0f, 2.2f };
const SoundEffect zoxball_sound_land = { "zoxball land", instrument_tock, 46, 50, 0.12f, 0.14f, 1.8f, 2.0f };
const SoundEffect zoxball_sound_draw = { "zoxball draw", instrument_ethereal, 48, 50, 0.6f, 0.65f, 1.7f, 1.8f };
const SoundEffect zoxball_sound_shut = { "zoxball shut", instrument_shut, 44, 46, 0.22f, 0.25f, 3.0f, 3.2f };
const SoundEffect zoxball_sound_wobble = { "zoxball wobble", instrument_tock, 40, 40, 0.16f, 0.16f, 2.6f, 2.6f };
const SoundEffect zoxball_sound_burst = { "zoxball burst", instrument_smash_clay, 44, 48, 0.4f, 0.45f, 2.2f, 2.4f };
const SoundEffect zoxball_sound_caught = { "zoxball caught", instrument_harp, 52, 52, 1.1f, 1.1f, 1.8f, 1.8f };
const SoundEffect zoxball_sound_collect = { "zoxball collect", instrument_harp, 57, 57, 0.5f, 0.5f, 1.5f, 1.5f };
