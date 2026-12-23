// Composes a song like a dungeon is generated
//  - the form is the floor plan: sections (rooms) in order, i.e. intro A A' B A outro
//  - motifs are room templates: a section reuses its motif, varied when it comes back (A')
//  - chord progressions are the corridors: a walk through a chord graph, each section ending
//      on a cadence (the last one on the tonic)
//  - layers are the decoration: melody, bass, arpeggio and pad, by the section's role
//  - its style (dat/song_styles.c) is what it all picks from: modes, tempo, instruments, rhythms, forms
//  - then it's performed (perform_song): the grid becomes timed notes (events), each with its own start
//      and length, so they overlap freely: strummed chords, grace notes, a player's looseness, swing
//  - deterministic from its seed, steps are eighth notes, bars 8 steps
#define song_max_steps 640
#define song_steps_per_bar 8
#define song_voices 4
#define song_voice_melody 0
#define song_voice_bass 1
#define song_voice_arpeggio 2
#define song_voice_pad 3
#define song_voice_drums 4      // performed only, off the grid (perform_drums)
#define song_motif_steps 16         // two bars
#define song_max_motifs 4
#define song_calm_max 3             // the calmest a song gets (compose_song)
#define song_max_events 3072     // the menu theme's echoes take the most
#define song_max_note_seconds 2.8f   // a sound's longest (MAX_SOUND_DATA)

typedef struct {
    byte note;          // note_frequencies index, 0 is a rest
    byte instrument;
    byte steps;         // how many steps it lasts
    float volume;
} SongNote;

typedef struct {
    SongNote voices[song_voices];
} SongStep;

// a performed note: when it starts (seconds from the song's start), how long it rings
typedef struct {
    float start;
    float seconds;
    byte note;
    byte instrument;
    byte voice;
    float volume;
} SongEvent;

typedef struct {
    byte role;
    byte motif;         // which motif (room template) its melody uses
    byte variation;     // 0 the motif as is, otherwise varied (A')
    byte bars;
    byte start_bar;
} SongSection;

// a motif: per step, an onset (or not), its scale degree offset and length
typedef struct {
    byte onset[song_motif_steps];
    sbyte degree[song_motif_steps];
    byte length[song_motif_steps];
} SongMotif;

typedef struct {
    uint steps_count;
    SongStep steps[song_max_steps];
    float step_seconds;
    byte tonic;             // melody octave tonic, note index
    byte mode;
    byte style;             // song_styles
    byte sections_count;
    SongSection sections[song_max_sections];
    SongMotif motifs[song_max_motifs];
    byte chords[song_max_steps / song_steps_per_bar];   // chord degree (0 to 6) per bar
    // the ensemble (picked from the seed)
    byte theme_lead;        // the music's instrument
    byte contrast_lead;     // contrast sections, and the varied themes (A')
    byte bass;
    byte arpeggio;
    byte pad;
    // the performance, sorted by start
    byte swing;
    float seconds;
    uint events_count;
    SongEvent events[song_max_events];
} Song;

// chord graph (corridors), from a chord degree to the next ones, weighted
const byte song_chord_next[7][4] = {
    { 3, 5, 6, 4 },     // i -> iv VI VII v
    { 4, 6, 0, 0 },     // ii -> v VII
    { 5, 3, 0, 0 },     // III -> VI iv
    { 0, 6, 4, 1 },     // iv -> i VII v ii
    { 0, 5, 0, 0 },     // v -> i VI
    { 3, 6, 2, 0 },     // VI -> iv VII III
    { 0, 2, 5, 0 },     // VII -> i III VI
};

static inline uint song_rand(uint* state) {
    *state = *state * 1103515245u + 12345u;
    return (*state >> 16) & 0x7fff;
}

// one of a style's picks (ended by 0)
static inline byte song_pick(uint* rng, const byte* picks) {
    byte count = 0;
    while (count < song_style_picks && picks[count]) {
        count++;
    }
    return picks[song_rand(rng) % count];
}

// an index, each as likely as its weight
static inline byte song_pick_weighted(uint* rng, const byte* weights, byte count) {
    int total = 0;
    for (int i = 0; i < count; i++) {
        total += weights[i];
    }
    int pick = song_rand(rng) % total;
    for (int i = 0; i < count; i++) {
        pick -= weights[i];
        if (pick < 0) {
            return i;
        }
    }
    return 0;
}

// a scale degree (any octave) to a note index, from the tonic
static inline int song_degree_note(const Song* song, int degree) {
    int octave = 0;
    while (degree < 0) {
        degree += 7;
        octave--;
    }
    octave += degree / 7;
    degree %= 7;
    return song->tonic + octave * 12 + song_modes[song->mode][degree];
}

// is the degree in the chord (its root, third or fifth)
static inline byte song_is_chord_tone(int degree, byte chord) {
    int d = ((degree - chord) % 7 + 7) % 7;
    return d == 0 || d == 2 || d == 4;
}

// the nearest chord tone to a degree
static inline int song_snap_to_chord(int degree, byte chord) {
    for (int offset = 0; offset < 4; offset++) {
        if (song_is_chord_tone(degree - offset, chord)) {
            return degree - offset;
        }
        if (song_is_chord_tone(degree + offset, chord)) {
            return degree + offset;
        }
    }
    return degree;
}

// a motif (room template): a two bar rhythm and a mostly stepwise contour
void compose_motif(uint* rng, const SongStyle* style, SongMotif* motif, byte busy) {
    memset(motif, 0, sizeof(SongMotif));
    int step = 0;
    int degree = (int) (song_rand(rng) % 3) * 2;    // root, third or fifth
    while (step < song_motif_steps) {
        // longer notes on strong beats, the last one held
        byte length = style->lengths[song_rand(rng) % (busy ? 3 : 5)];
        if (step % 4 == 0 && song_rand(rng) % 3 == 0) {
            length = 4;
        }
        if (step + length > song_motif_steps) {
            length = song_motif_steps - step;
        }
        // rests now and then, never on the first step
        const byte rest = step > 0 && song_rand(rng) % style->rests == 0;
        if (!rest) {
            motif->onset[step] = 1;
            motif->degree[step] = degree;
            motif->length[step] = length;
        }
        step += length;
        // mostly steps, sometimes a leap, pulled back to the middle
        static const sbyte moves[] = { -1, 1, -1, 1, -2, 2, 0, -3, 3 };
        degree += moves[song_rand(rng) % 9];
        if (degree > 7) {
            degree -= 2;
        } else if (degree < -3) {
            degree += 2;
        }
    }
}

// walks the chord graph for a section, ending on a cadence
static inline void compose_chords(uint* rng, Song* song, const SongSection* section, byte last) {
    byte chord = 0;
    for (int bar = 0; bar < section->bars; bar++) {
        const int index = section->start_bar + bar;
        if (bar == 0) {
            // contrast and climax sections start away from home
            chord = section->role == song_role_contrast ? 5 : section->role == song_role_climax ? 3 : 0;
        } else if (bar == section->bars - 1) {
            // cadence: home at the end of the song, otherwise the dominant leads on
            chord = last ? 0 : (song_rand(rng) % 2 ? 4 : 6);
        } else {
            const byte* next = song_chord_next[chord];
            byte options = 0;
            while (options < 4 && (options == 0 || next[options])) {
                options++;
            }
            chord = next[song_rand(rng) % options];
        }
        song->chords[index] = chord;
    }
}

// is a note in the song's key
static inline byte song_in_key(const Song* song, int note) {
    const int semitone = ((note - song->tonic) % 12 + 12) % 12;
    for (int d = 0; d < 7; d++) {
        if (song_modes[song->mode][d] == semitone) {
            return 1;
        }
    }
    return 0;
}

// the next note in the key, above (direction 1) or below (-1)
static inline int song_key_neighbour(const Song* song, int note, int direction) {
    for (int i = 1; i <= 3; i++) {
        if (song_in_key(song, note + i * direction)) {
            return note + i * direction;
        }
    }
    return note;
}

// fills a note if the step's voice is free
static inline void song_set_note(Song* song, int step, byte voice, int note, byte instrument, byte steps, float volume) {
    if (step < 0 || step >= (int) song->steps_count || note <= 0 || note >= notes_max) {
        return;
    }
    song->steps[step].voices[voice] = (SongNote) { (byte) note, instrument, steps, volume };
}

static inline void song_add_event(Song* song, float start, float seconds, int note, byte instrument, byte voice, float volume) {
    if (song->events_count >= song_max_events || note <= 0 || note >= notes_max) {
        return;
    }
    song->events[song->events_count++] = (SongEvent) { fmaxf(0, start), fminf(song_max_note_seconds, seconds),
        (byte) note, instrument, voice, volume };
}

// puts the events in order of start (an insertion sort, they're nearly sorted already)
void song_sort_events(Song* song) {
    for (uint i = 1; i < song->events_count; i++) {
        const SongEvent event = song->events[i];
        int j = (int) i - 1;
        while (j >= 0 && song->events[j].start > event.start) {
            song->events[j + 1] = song->events[j];
            j--;
        }
        song->events[j + 1] = event;
    }
}

// a step's drums, two half steps of its bar's patterns, a crash as a busy section starts
static void perform_drums(Song* song, const SongSection* section, uint step, float start, float half_step) {
    const SongStyle* style = &song_styles[song->style];
    const SongDrum* drums = style->drums;
    const int bar = step / song_steps_per_bar - section->start_bar;
    const byte busy = section->role == song_role_contrast || section->role == song_role_climax;
    for (byte d = 0; d < song_drums && drums[d].instrument; d++) {
        const char* beat = bar == section->bars - 1 ? drums[d].fill : busy ? drums[d].busy : drums[d].theme;
        for (byte h = 0; h < 2; h++) {
            const char hit = beat[step % song_steps_per_bar * 2 + h];
            if (hit != '.') {
                song_add_event(song, start + h * half_step, drums[d].seconds, drums[d].note, drums[d].instrument,
                    song_voice_drums, style->volume * drums[d].volume * (hit == 'o' ? 0.45f : 1));
            }
        }
    }
    if (drums[0].instrument && busy && step == section->start_bar * song_steps_per_bar) {
        song_add_event(song, start, 2, 74, instrument_crash, song_voice_drums, style->volume * 0.5f);
    }
}

// plays the composed grid like a player would, into timed notes (events)
//  - a few milliseconds loose and a touch louder or softer, the first note right on time
//  - some songs swing (its style's swings): off beats a little late
//  - grace notes lead into some leaps on strong beats, from the next note in the key
//  - pads are full chords (root, third, fifth), strummed upward
//  - held notes (not the melody) ring a little past their steps
void perform_song(uint* rng, Song* song) {
    const float step_seconds = song->step_seconds;
    const byte swings = song_styles[song->style].swings;
    song->swing = song_rand(rng) % int_max(1, swings) == 0 && swings;
    const float swing = song->swing ? 0.12f * step_seconds : 0;
    song->events_count = 0;
    const SongSection* section = song->sections;
    int last_melody = 0;
    for (uint s = 0; s < song->steps_count; s++) {
        section += s >= (uint) (section->start_bar + section->bars) * song_steps_per_bar;
        perform_drums(song, section, s, s * step_seconds, step_seconds / 2);
        const float at = s * step_seconds + (s % 2 ? swing : 0);
        const byte chord = song->chords[s / song_steps_per_bar];
        for (byte v = 0; v < song_voices; v++) {
            const SongNote n = song->steps[s].voices[v];
            if (!n.note) {
                continue;
            }
            const float loose = s == 0 ? 0 : ((int) (song_rand(rng) % 17) - 8) * 0.001f;
            const float dynamics = 0.93f + 0.14f * (song_rand(rng) % 100) / 100.0f;
            const float start = at + loose;
            const float held = n.steps * step_seconds * 1.1f;
            if (v == song_voice_melody) {
                if (last_melody && abs(n.note - last_melody) >= 4 && s % 4 == 0 && song_rand(rng) % 3 == 0) {
                    const int grace = song_key_neighbour(song, n.note, n.note > last_melody ? -1 : 1);
                    song_add_event(song, start - 0.07f, 0.09f, grace, n.instrument, v, n.volume * 0.55f);
                }
                last_melody = n.note;
                song_add_event(song, start, n.steps * step_seconds, n.note, n.instrument, v, n.volume * dynamics);
            } else if (v == song_voice_pad && n.instrument != instrument_bell) {
                const int chord_notes[3] = {
                    song_degree_note(song, chord) - 12,
                    song_degree_note(song, chord + 2) - 12,
                    song_degree_note(song, chord + 4) - 12
                };
                for (int c = 0; c < 3; c++) {
                    song_add_event(song, start + c * 0.03f, held, chord_notes[c], n.instrument, v, n.volume * 0.75f);
                }
            } else {
                song_add_event(song, start, held, n.note, n.instrument, v, n.volume * dynamics);
            }
        }
    }
    song_sort_events(song);
    song->seconds = song->steps_count * step_seconds;
}

// a bar's bass, a style's pattern over its chord's root, a high one an octave down (under the melody)
static void compose_bass(Song* song, const SongBassNote* pattern, int bar_step, byte chord, float loudness) {
    for (int i = 0; i < song_bass_notes && pattern[i].steps; i++) {
        const SongBassNote note = pattern[i];
        const int degree = chord + note.degree;
        song_set_note(song, bar_step + note.step, song_voice_bass, song_degree_note(song, degree > 8 ? degree - 7 : degree) - 24,
            song->bass, note.steps, (note.degree ? 0.45f : 0.5f) * loudness);
    }
}

// a song in a style (song_styles), its theme played by lead_instrument
//  - calm (a town's), 1 to song_calm_max: past its style's slowest, a tenth more each, its busy sections as sparse as the
//    rest; the calmest leaves the arpeggio to its intro
void compose_song(uint seed, byte lead_instrument, byte style_index, byte calm, Song* song) {
    memset(song, 0, sizeof(Song));
    uint rng = seed ? seed : 1;
    const SongStyle* style = &song_styles[style_index];
    song->style = style_index;
    // key, mode and tempo
    song->mode = song_pick_weighted(&rng, style->modes, song_modes_count);
    song->tonic = 52 + song_rand(&rng) % 8;     // E4 to B4
    const float slowest = style->step_seconds.y;
    const float2 tempo = calm ? (float2) { slowest * (0.9f + 0.1f * calm), slowest * (1 + 0.1f * calm) } : style->step_seconds;
    song->step_seconds = tempo.x + (tempo.y - tempo.x) * (song_rand(&rng) % 100) / 100.0f;
    // the ensemble, the contrast lead always differs from the theme's
    song->theme_lead = lead_instrument;
    do {
        song->contrast_lead = song_pick(&rng, style->contrast_leads);
    } while (song->contrast_lead == song->theme_lead);
    song->bass = song_pick(&rng, style->basses);
    song->arpeggio = song_pick(&rng, style->arpeggios);
    song->pad = song_pick(&rng, style->pads);
    // floor plan
    const SongFormSection* form = song_forms[song_pick_weighted(&rng, style->forms, song_forms_count)];
    int bar = 0;
    for (int i = 0; i < song_max_sections && form[i].role != 255; i++) {
        if ((bar + form[i].bars) * song_steps_per_bar > song_max_steps) {
            break;
        }
        song->sections[i] = (SongSection) { form[i].role, form[i].motif, form[i].variation, form[i].bars, (byte) bar };
        bar += form[i].bars;
        song->sections_count++;
    }
    song->steps_count = bar * song_steps_per_bar;
    // room templates, contrast and climax motifs are busier
    for (int m = 0; m < song_max_motifs; m++) {
        compose_motif(&rng, style, &song->motifs[m], m > 0 && !calm);
    }
    // corridors
    for (int s = 0; s < song->sections_count; s++) {
        compose_chords(&rng, song, &song->sections[s], s == song->sections_count - 1 && !style->drives);
    }
    // decorate each room
    for (int s = 0; s < song->sections_count; s++) {
        const SongSection* section = &song->sections[s];
        const SongMotif* motif = &song->motifs[section->motif];
        const byte role = section->role;
        // as loud as the menu's imported song (its piano notes peak near 0.75)
        const float loudness = style->volume * (
            role == song_role_climax ? 1.0f :
            role == song_role_contrast ? 0.95f :
            role == song_role_intro || role == song_role_outro ? 0.75f : 0.9f);
        // contrast sections and varied themes change instrument (the melody's register suits a cello too)
        const byte lead = role == song_role_contrast || section->variation == 1 ? song->contrast_lead : song->theme_lead;
        // the variation shifts the motif's second half, or thins it (outro)
        const int shift = section->variation == 1 ? 1 + (int) (song_rand(&rng) % 2) : 0;
        for (int b = 0; b < section->bars; b++) {
            const int bar_index = section->start_bar + b;
            const byte chord = song->chords[bar_index];
            const int bar_step = bar_index * song_steps_per_bar;
            const byte is_last_bar = b == section->bars - 1;
            // melody, not in the intro
            if (role != song_role_intro) {
                for (int i = 0; i < song_steps_per_bar; i++) {
                    const int motif_step = (b % 2) * song_steps_per_bar + i;
                    if (!motif->onset[motif_step]) {
                        continue;
                    }
                    // the outro keeps only its strong beats
                    if (section->variation == 2 && i % 4 != 0) {
                        continue;
                    }
                    int degree = motif->degree[motif_step] + (b >= 2 ? shift : 0);
                    // strong beats sit on the chord
                    if (i % 4 == 0) {
                        degree = song_snap_to_chord(degree, chord);
                    }
                    byte steps = motif->length[motif_step];
                    if (i + steps > song_steps_per_bar) {
                        steps = song_steps_per_bar - i;
                    }
                    song_set_note(song, bar_step + i, song_voice_melody, song_degree_note(song, degree),
                        lead, steps, loudness * (i % 4 == 0 ? 1.0f : 0.85f));
                }
            }
            const byte full = role == song_role_contrast || role == song_role_climax;
            compose_bass(song, full && !calm ? style->busy_bass : style->bass, bar_step, chord, loudness);
            // arpeggio: music box in the intro, the ensemble's in the contrast and climax
            if (role == song_role_intro || (full && calm < song_calm_max) || (style->arpeggio_always && role == song_role_theme && !calm)) {
                const byte instrument = role == song_role_intro ? instrument_music_box : song->arpeggio;
                for (int i = 0; i < song_steps_per_bar; i += 1 + (role == song_role_intro || calm)) {
                    if (style->arpeggio[i] != song_rest) {
                        song_set_note(song, bar_step + i, song_voice_arpeggio,
                            song_degree_note(song, chord + style->arpeggio[i]) - 12, instrument, 2, 0.35f * loudness);
                    }
                }
            }
            // pad: a quiet chord under the theme every other bar
            if (role == song_role_theme && b % 2 == 0) {
                song_set_note(song, bar_step, song_voice_pad, song_degree_note(song, chord + 2) - 12,
                    song->pad, 8, 0.2f * loudness);
            }
            // pad: holding the chord in the climax, a deep bell rings it in
            if (role == song_role_climax) {
                if (b == 0) {
                    song_set_note(song, bar_step, song_voice_pad, song_degree_note(song, chord) - 24,
                        instrument_bell, 8, 0.45f * loudness);
                } else {
                    song_set_note(song, bar_step, song_voice_pad, song_degree_note(song, chord + 2) - 12,
                        song->pad, 8, 0.3f * loudness);
                }
            }
            // the song ends home, the tonic held over the last bar
            if (s == song->sections_count - 1 && is_last_bar && !style->drives) {
                for (int i = 0; i < song_steps_per_bar; i++) {
                    song->steps[bar_step + i].voices[song_voice_melody].note = 0;
                }
                song_set_note(song, bar_step, song_voice_melody, song->tonic, song->theme_lead, 8, 0.9f * loudness);
            }
        }
    }
    perform_song(&rng, song);
}
