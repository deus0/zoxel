// What a song is composed from (fun/compose.c): modes, floor plans and styles
//  - a style is a realm's kind of music: every song of a realm shares one, each song picks from it by its own seed
//  - picks (instruments) are lists ended by 0, one named twice is likelier; weights are a chance each, 0 never
//  - steps are eighth notes, 8 a bar
#define song_role_intro 0
#define song_role_theme 1
#define song_role_contrast 2
#define song_role_climax 3
#define song_role_outro 4
#define song_max_sections 14

// modes, as semitones per scale degree
#define song_modes_count 8
const byte song_modes[song_modes_count][7] = {
    { 0, 2, 3, 5, 7, 8, 10 },   // aeolian (minor)
    { 0, 2, 3, 5, 7, 9, 10 },   // dorian
    { 0, 1, 3, 5, 7, 8, 10 },   // phrygian
    { 0, 2, 3, 5, 7, 8, 11 },   // harmonic minor
    { 0, 2, 4, 5, 7, 9, 11 },   // major
    { 0, 2, 4, 6, 7, 9, 11 },   // lydian
    { 0, 2, 4, 5, 7, 9, 10 },   // mixolydian
    { 0, 1, 4, 5, 7, 8, 10 },   // phrygian dominant
};
const char* const song_mode_names[song_modes_count] = {
    "aeolian", "dorian", "phrygian", "harmonic minor", "major", "lydian", "mixolydian", "phrygian dominant"
};

// forms (floor plans), roles with motifs, 255 ends it
typedef struct {
    byte role;
    byte motif;
    byte variation;
    byte bars;
} SongFormSection;
#define song_forms_count 7
const SongFormSection song_forms[song_forms_count][song_max_sections] = {
    {   // a ballad: intro A A' B A' C B' A outro
        { song_role_intro, 0, 0, 4 }, { song_role_theme, 0, 0, 4 }, { song_role_theme, 0, 1, 4 },
        { song_role_contrast, 1, 0, 4 }, { song_role_theme, 0, 1, 4 }, { song_role_climax, 2, 0, 4 },
        { song_role_contrast, 1, 1, 4 }, { song_role_theme, 0, 0, 4 }, { song_role_outro, 0, 2, 4 },
        { 255 }
    },
    {   // a journey: intro A B A' B' C C' A B outro
        { song_role_intro, 0, 0, 2 }, { song_role_theme, 0, 0, 4 }, { song_role_contrast, 1, 0, 4 },
        { song_role_theme, 0, 1, 4 }, { song_role_contrast, 1, 1, 4 }, { song_role_climax, 2, 0, 4 },
        { song_role_climax, 2, 1, 4 }, { song_role_theme, 0, 0, 4 }, { song_role_contrast, 1, 0, 4 },
        { song_role_outro, 0, 2, 2 }, { 255 }
    },
    {   // a wander: A A' B A C A' B' C' A outro
        { song_role_theme, 0, 0, 4 }, { song_role_theme, 0, 1, 4 }, { song_role_contrast, 1, 0, 4 },
        { song_role_theme, 0, 0, 4 }, { song_role_climax, 2, 0, 4 }, { song_role_theme, 0, 1, 4 },
        { song_role_contrast, 1, 1, 4 }, { song_role_climax, 2, 1, 4 }, { song_role_theme, 0, 0, 4 },
        { song_role_outro, 0, 2, 2 }, { 255 }
    },
    {   // a round dance: intro A A' B B' A C C' D A B A' outro
        { song_role_intro, 0, 0, 2 }, { song_role_theme, 0, 0, 4 }, { song_role_theme, 0, 1, 4 },
        { song_role_contrast, 1, 0, 4 }, { song_role_contrast, 1, 1, 4 }, { song_role_theme, 0, 0, 4 },
        { song_role_climax, 2, 0, 4 }, { song_role_climax, 2, 1, 4 }, { song_role_contrast, 3, 0, 4 },
        { song_role_theme, 0, 0, 4 }, { song_role_contrast, 1, 0, 4 }, { song_role_theme, 0, 1, 4 },
        { song_role_outro, 0, 2, 2 }, { 255 }
    },
    {   // a dream, long rooms: intro A B A' C outro
        { song_role_intro, 0, 0, 4 }, { song_role_theme, 0, 0, 8 }, { song_role_contrast, 1, 0, 8 },
        { song_role_theme, 0, 1, 8 }, { song_role_climax, 2, 0, 4 }, { song_role_outro, 0, 2, 4 }, { 255 }
    },
    {   // a charge, straight in and round again: A C A' B C' A D C
        { song_role_theme, 0, 0, 4 }, { song_role_climax, 2, 0, 4 }, { song_role_theme, 0, 1, 4 },
        { song_role_contrast, 1, 0, 4 }, { song_role_climax, 2, 1, 4 }, { song_role_theme, 0, 0, 4 },
        { song_role_contrast, 3, 0, 8 }, { song_role_climax, 2, 0, 8 }, { 255 }
    },
    {   // a siege, it builds and falls back: A A' B C A B' C' D C
        { song_role_theme, 0, 0, 4 }, { song_role_theme, 0, 1, 4 }, { song_role_contrast, 1, 0, 4 },
        { song_role_climax, 2, 0, 8 }, { song_role_theme, 0, 0, 4 }, { song_role_contrast, 1, 1, 4 },
        { song_role_climax, 2, 1, 4 }, { song_role_contrast, 3, 0, 4 }, { song_role_climax, 2, 0, 4 }, { 255 }
    },
};

// a bass note in its bar: its step, its degree over the chord's root, how many steps it lasts (0 ends the pattern)
typedef struct {
    byte step;
    byte degree;
    byte steps;
} SongBassNote;

#define song_bass_notes 8        // a bar's at most

// a drum's bars, a character a half step: x a hit, o a soft one, . none
typedef struct {
    byte instrument;        // 0 ends a style's drums
    byte note;
    float volume;
    float seconds;
    const char* theme;
    const char* busy;       // contrasts and climaxes
    const char* fill;       // a section's last bar, leading into the next
} SongDrum;
#define song_drums 5

#define song_style_picks 5
#define song_rest 127           // in an arpeggio
typedef struct {
    const char* name;
    byte modes[song_modes_count];               // weights
    byte forms[song_forms_count];               // weights
    float2 step_seconds;                        // its tempo, from its fastest to its slowest
    byte leads[song_style_picks];
    byte calm_leads[song_style_picks];          // a calm song's (a town's)
    byte contrast_leads[song_style_picks];      // one at least isn't a lead
    byte basses[song_style_picks];
    byte arpeggios[song_style_picks];
    byte pads[song_style_picks];
    byte lengths[5];                            // a melody's notes, busy sections roll the first three
    byte rests;                                 // one in how many notes is a rest
    byte swings;                                // one in how many songs swings
    SongBassNote bass[song_bass_notes];                       // under themes
    SongBassNote busy_bass[song_bass_notes];                  // under contrasts and climaxes
    sbyte arpeggio[8];                          // degrees over the chord's root, a step each
    byte arpeggio_always;                       // under themes too
    SongDrum drums[song_drums];
    byte drives;                                // it never rests or ends: the next round starts on its last beat
    float volume;                               // evens styles out (tst music_styles)
} SongStyle;

#define song_styles_count 7             // a realm's songs
#define song_battle_styles_count 3      // its battles', after those
const SongStyle song_styles[song_styles_count + song_battle_styles_count] = {
    {
        .name = "ballad",
        .modes = { 5, 4, 2, 2, 2, 1 },          // melancholic ones are likelier
        .forms = { 1, 1, 1 },
        .step_seconds = { 0.26f, 0.38f },
        .leads = { instrument_soft_piano },
        .calm_leads = { instrument_flute },
        .contrast_leads = { instrument_harp, instrument_music_box, instrument_cello, instrument_choir },
        .basses = { instrument_cello, instrument_cello, instrument_soft_piano },
        .arpeggios = { instrument_harp, instrument_music_box, instrument_soft_piano },
        .pads = { instrument_choir, instrument_choir, instrument_cello },
        .lengths = { 1, 2, 2, 3, 4 },
        .rests = 7,
        .swings = 3,
        .bass = { { 0, 0, 8 } },
        .busy_bass = { { 0, 0, 4 }, { 4, 4, 4 } },
        .arpeggio = { 0, 2, 4, 7, 4, 2, 0, 2 },
        .volume = 1,
    },
    {   // sails up: bright, marching fifths, dotted tunes
        .name = "voyage",
        .modes = { 0, 2, 0, 0, 3, 0, 4 },
        .forms = { 0, 0, 1, 2 },
        .step_seconds = { 0.235f, 0.275f },
        .leads = { instrument_flute, instrument_organ },
        .calm_leads = { instrument_harp, instrument_flute },
        .contrast_leads = { instrument_cello, instrument_choir, instrument_music_box },
        .basses = { instrument_soft_piano },
        .arpeggios = { instrument_harp, instrument_soft_piano },
        .pads = { instrument_choir, instrument_cello },
        .lengths = { 3, 1, 2, 2, 4 },
        .rests = 10,
        .swings = 0,
        .bass = { { 0, 0, 4 }, { 4, 4, 4 } },
        .busy_bass = { { 0, 0, 2 }, { 2, 4, 2 }, { 4, 0, 2 }, { 6, 4, 2 } },
        .arpeggio = { 0, song_rest, 4, 2, 7, song_rest, 4, 2 },
        .volume = 0.9f,
    },
    {   // plucked strings over a three three two beat, a half step over home
        .name = "desert",
        .modes = { 0, 0, 2, 1, 0, 0, 0, 5 },
        .forms = { 1, 2, 2, 1 },
        .step_seconds = { 0.245f, 0.31f },
        .leads = { instrument_guitar, instrument_harp },
        .calm_leads = { instrument_flute, instrument_harp },
        .contrast_leads = { instrument_cello, instrument_flute, instrument_music_box },
        .basses = { instrument_soft_piano },
        .arpeggios = { instrument_harp, instrument_guitar },
        .pads = { instrument_cello, instrument_choir },
        .lengths = { 1, 1, 2, 3, 2 },
        .rests = 8,
        .swings = 0,
        .bass = { { 0, 0, 6 }, { 6, 4, 2 } },
        .busy_bass = { { 0, 0, 3 }, { 3, 4, 3 }, { 6, 0, 2 } },
        .arpeggio = { 0, song_rest, 4, 7, song_rest, 4, 2, song_rest },
        .arpeggio_always = 1,
        .volume = 0.7f,
    },
    {   // still and glassy, long notes with room between them
        .name = "frost",
        .modes = { 2, 0, 0, 0, 1, 5 },
        .forms = { 1, 0, 0, 0, 3 },
        .step_seconds = { 0.36f, 0.46f },
        .leads = { instrument_synth_glass, instrument_music_box },
        .calm_leads = { instrument_choir, instrument_flute },
        .contrast_leads = { instrument_soft_piano, instrument_cello, instrument_choir },
        .basses = { instrument_cello },
        .arpeggios = { instrument_music_box, instrument_harp },
        .pads = { instrument_synth_pad, instrument_choir },
        .lengths = { 2, 2, 4, 4, 6 },
        .rests = 5,
        .swings = 0,
        .bass = { { 0, 0, 8 } },
        .busy_bass = { { 0, 0, 8 } },
        .arpeggio = { 0, song_rest, 4, song_rest, 8, song_rest, 4, song_rest },
        .volume = 1.1f,
    },
    {   // a village dance: quick, always swinging, the bass hopping
        .name = "dance",
        .modes = { 1, 4, 0, 0, 3, 0, 3 },
        .forms = { 0, 0, 0, 1 },
        .step_seconds = { 0.2f, 0.24f },
        .leads = { instrument_flute, instrument_harp, instrument_guitar },
        .calm_leads = { instrument_soft_piano, instrument_harp },
        .contrast_leads = { instrument_music_box, instrument_soft_piano, instrument_guitar },
        .basses = { instrument_cello },
        .arpeggios = { instrument_guitar, instrument_harp },
        .pads = { instrument_cello, instrument_choir },
        .lengths = { 1, 1, 2, 2, 3 },
        .rests = 9,
        .swings = 1,
        .bass = { { 0, 0, 2 }, { 4, 4, 2 } },
        .busy_bass = { { 0, 0, 2 }, { 3, 0, 1 }, { 4, 4, 2 }, { 6, 2, 2 } },
        .arpeggio = { song_rest, song_rest, 2, 4, song_rest, song_rest, 2, 4 },
        .arpeggio_always = 1,
        .volume = 0.75f,
    },
    {   // synths at night: a pulsing bass, an arpeggio that never stops
        .name = "dusk",
        .modes = { 4, 2, 2, 2 },
        .forms = { 2, 1, 1, 0, 1 },
        .step_seconds = { 0.26f, 0.33f },
        .leads = { instrument_synth_lead },
        .calm_leads = { instrument_synth_glass, instrument_soft_piano },
        .contrast_leads = { instrument_choir, instrument_synth_glass, instrument_cello },
        .basses = { instrument_synth_bass },
        .arpeggios = { instrument_synth_glass },
        .pads = { instrument_synth_pad },
        .lengths = { 2, 1, 3, 4, 4 },
        .rests = 6,
        .swings = 0,
        .bass = { { 0, 0, 4 }, { 4, 0, 4 } },
        .busy_bass = { { 0, 0, 2 }, { 2, 0, 2 }, { 4, 0, 2 }, { 6, 4, 2 } },
        .arpeggio = { 0, 4, 7, 4, 9, 4, 7, 4 },
        .arpeggio_always = 1,
        .volume = 0.8f,
    },
    {   // sung slowly in a big hall
        .name = "hymn",
        .modes = { 3, 4, 0, 1, 2, 0, 1 },
        .forms = { 3, 0, 1, 0, 2 },
        .step_seconds = { 0.31f, 0.4f },
        .leads = { instrument_choir, instrument_cello },
        .calm_leads = { instrument_music_box, instrument_soft_piano },
        .contrast_leads = { instrument_organ, instrument_harp, instrument_cello },
        .basses = { instrument_cello, instrument_organ },
        .arpeggios = { instrument_harp, instrument_soft_piano },
        .pads = { instrument_choir, instrument_organ },
        .lengths = { 2, 2, 3, 4, 4 },
        .rests = 12,
        .swings = 0,
        .bass = { { 0, 0, 8 } },
        .busy_bass = { { 0, 0, 4 }, { 4, 2, 4 } },
        .arpeggio = { 0, song_rest, 2, song_rest, 4, song_rest, 2, song_rest },
        .volume = 1,
    },
    {   // a cavalry: brass and strings over galloping drums
        .name = "charge",
        .modes = { 3, 1, 0, 3 },
        .forms = { 0, 0, 0, 0, 0, 2, 1 },
        .step_seconds = { 0.165f, 0.182f },
        .leads = { instrument_trumpet, instrument_violin },
        .contrast_leads = { instrument_violin, instrument_choir, instrument_organ },
        .basses = { instrument_synth_bass },
        .arpeggios = { instrument_guitar, instrument_harp },
        .pads = { instrument_choir, instrument_organ },
        .lengths = { 1, 2, 2, 3, 4 },
        .rests = 12,
        .bass = { { 0, 0, 1 }, { 1, 0, 1 }, { 2, 0, 1 }, { 3, 0, 1 }, { 4, 0, 1 }, { 5, 0, 1 }, { 6, 4, 1 }, { 7, 4, 1 } },
        .busy_bass = { { 0, 0, 1 }, { 1, 0, 1 }, { 2, 7, 1 }, { 3, 0, 1 }, { 4, 0, 1 }, { 5, 7, 1 }, { 6, 4, 1 }, { 7, 2, 1 } },
        .arpeggio = { 0, 4, 7, 4, 0, 4, 9, 7 },
        .arpeggio_always = 1,
        .drums = {
            { instrument_kick, 21, 0.75f, 0.3f, "x..xx..xx..xx..x", "x.xxx.xxx.xxx.xx", "x.x.x.x.x.x.x.x." },
            { instrument_snare, 42, 0.5f, 0.25f, "....x.......x..o", "....x..o....x.oo", "x.o.x.oox.xxxxxx" },
            { instrument_hat, 78, 0.28f, 0.1f, "x.o.x.o.x.o.x.o.", "x.x.x.x.x.x.x.x.", "................" },
        },
        .drives = 1,
        .volume = 0.66f,
    },
    {   // machines: a synth bass that never lets go, a hollow lead over it
        .name = "clash",
        .modes = { 3, 1, 4, 1, 0, 0, 0, 2 },
        .forms = { 0, 0, 0, 0, 0, 1, 2 },
        .step_seconds = { 0.178f, 0.2f },
        .leads = { instrument_synth_lead },
        .contrast_leads = { instrument_choir, instrument_edm, instrument_violin },
        .basses = { instrument_synth_bass },
        .arpeggios = { instrument_synth_glass, instrument_edm },
        .pads = { instrument_synth_pad },
        .lengths = { 1, 1, 2, 3, 3 },
        .rests = 8,
        .bass = { { 0, 0, 1 }, { 1, 0, 1 }, { 2, 0, 1 }, { 3, 7, 1 }, { 4, 0, 1 }, { 5, 0, 1 }, { 6, 7, 1 }, { 7, 6, 1 } },
        .busy_bass = { { 0, 0, 1 }, { 1, 7, 1 }, { 2, 0, 1 }, { 3, 7, 1 }, { 4, 0, 1 }, { 5, 7, 1 }, { 6, 4, 1 }, { 7, 6, 1 } },
        .arpeggio = { 0, 2, 4, 7, 9, 7, 4, 2 },
        .arpeggio_always = 1,
        .drums = {
            { instrument_kick, 21, 0.85f, 0.3f, "x...x...x...x...", "x...x...x...x.x.", "x...x...x.x.xxxx" },
            { instrument_snare, 42, 0.52f, 0.25f, "....x.......x...", "....x.......x..x", "....x...x.x.xxxx" },
            { instrument_hat, 78, 0.32f, 0.1f, "..x...x...x...x.", "x.xxx.xxx.xxx.xx", "x.x.x.x.x.x....." },
        },
        .drives = 1,
        .volume = 0.72f,
    },
    {   // hunted: big skins in threes, low voices, a half step over home
        .name = "hunt",
        .modes = { 0, 0, 4, 2, 0, 0, 0, 3 },
        .forms = { 0, 0, 0, 0, 0, 1, 2 },
        .step_seconds = { 0.185f, 0.21f },
        .leads = { instrument_violin, instrument_guitar },
        .contrast_leads = { instrument_choir, instrument_trumpet, instrument_flute },
        .basses = { instrument_synth_bass, instrument_soft_piano },
        .arpeggios = { instrument_guitar, instrument_harp },
        .pads = { instrument_choir },
        .lengths = { 1, 1, 2, 3, 3 },
        .rests = 7,
        .bass = { { 0, 0, 2 }, { 3, 0, 2 }, { 6, 4, 2 } },
        .busy_bass = { { 0, 0, 1 }, { 1, 0, 1 }, { 3, 0, 1 }, { 4, 0, 1 }, { 6, 4, 1 }, { 7, 4, 1 } },
        .arpeggio = { 0, song_rest, 4, 7, song_rest, 4, 8, 7 },
        .arpeggio_always = 1,
        .drums = {
            { instrument_tom, 26, 0.7f, 0.4f, "x..o..x..o..x.o.", "x.ox..x.ox..x.xx", "x..x..x..x..x.x." },
            { instrument_tom, 33, 0.56f, 0.4f, "...x.....x....x.", "..x..x..x..x.x..", "..x..x..x..x.x.x" },
            { instrument_kick, 21, 0.6f, 0.3f, "x.....x.....x...", "x.....x.....x...", "x.....x.....x..." },
            { instrument_snare, 42, 0.36f, 0.25f, "................", "......x.......x.", "x.xxx.xxx.xxxxxx" },
        },
        .drives = 1,
        .volume = 0.74f,
    },
};
