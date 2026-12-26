// tst: character_journal_frame, a character's journal is loaded, unloaded and begun the frame it's asked, by the real frames
//  - on character_saves' bare fixture. Each asked by a worker (zox_tst_ask, saves), checked at that same frame's end: one leaves,
//    comes back, leaves disabled (quit before its chunk's in), and a respawn's new one takes the file its old one lets go
//    of in the one frame, its ID given that frame too
//  - a disk that's full: tried again each frame with nobody asking, till there's room
//  - one whose ID is late: its journal waits, and begins the frame its ID is there
//  - nobody asks: character_journal_system is off, no merge
//  - run: bash bsh/tst.sh character_journal_frame (zox_cores=<n>: that many workers)
static zox_tst_csave zox_tst_jframe;
static entity zox_tst_jframe_new;
static FILE* zox_tst_jframe_stream;
static int zox_tst_jframe_now;

static entity zox_tst_jframe_spawn(ecs* world, const zox_tst_csave* t) {
    const entity e = zox_ins(world, prefab_character3_player);
    zox_link(world, e, PlayerLink, t->player);
    zox_link(world, e, RealmLink, t->realm);
    zox_tst_ask(world, e, zox_id(CharacterJournalBind));
    return e;
}

static byte zox_tst_journal_frame_ready(ecs* world) {
    zox_tst_csave* t = &zox_tst_jframe;
    const entity unload = zox_id(CharacterJournalUnload);
    const byte on = !zox_is_disabled(zox_id(character_journal_system));
    zox_tst_progress(zox_tst_jframe_now);
    switch (zox_tst_jframe_now++) {
        case 0:
            *t = zox_tst_csave_begin(world, "character_journal_frame");
            zox_link(world, t->character, RealmLink, t->realm);      // its stats are asked for by the real frames
            zox_tst_ask(world, t->character, unload);
            return 0;
        case 1:
            zox_tst_check(!zox_alive(t->character), "asked to leave, it's here at the frame's end");
            zox_tst_ask(world, t->player, zox_id(CharacterJournalLoad));
            return 0;
        case 2:
            t->character = zox_get_link(world, t->player, CharacterLink);
            zox_tst_check(zox_valid(t->character) && zox_is_disabled(t->character), "asked to load, it isn't here at the frame's end");
            zox_tst_ask(world, t->character, unload);
            return 0;
        case 3:
            zox_tst_check(!zox_alive(t->character), "disabled, asked to leave, it's here at the frame's end");
            zox_tst_ask(world, t->player, zox_id(CharacterJournalLoad));
            return 0;
        case 4:     // a respawn: the old one out, a new one in
            t->character = zox_get_link(world, t->player, CharacterLink);
            if (!zox_valid(t->character)) {
                zox_tst_check(0, "asked to load again, it isn't here at the frame's end");
                return 1;
            }
            zox_tst_ask(world, t->character, unload);
            zox_tst_jframe_new = zox_tst_jframe_spawn(world, t);
            return 0;
        case 5: {
            zox_tst_check(!zox_alive(t->character), "respawned, the old one is here at the frame's end");
            t->character = zox_tst_jframe_new;
            const ID* id = zox_get(t->character, ID);
            zox_tst_check(id && id->value && zox_has(t->character, SaveJournal), "respawned, the new one has no journal at the frame's end");
            zox_link(world, t->player, CharacterLink, t->character);
            return 0;
        }
        case 6:
            zox_tst_check(!on, "nobody asks, and its merge is there");
            zox_tst_jframe_stream = zox_tst_csave_full_disk(world, t);
            zox_setv(t->character, Position3D, ((float3) { 9, 5, 9 }));
            zox_tst_ask(world, t->character, unload);
            return 0;
        case 7:
            return 0;
        case 8: {
            const byte kept = zox_alive(t->character) && zox_has(t->character, CharacterJournalFailed);
            zox_tst_check(kept && on, "its save failed, it isn't kept and tried again");
            if (!kept) {
                return 1;
            }
            FileLink* file = zox_getm(t->character, FileLink);
            fclose(file->value);
            file->value = zox_tst_jframe_stream;    // room again
            return 0;
        }
        case 9:
            zox_tst_check(!zox_alive(t->character), "there's room again, it isn't saved at the frame's end");
            return 0;
        case 10:
            zox_tst_check(!on, "it saved, and its merge is there");
            t->character = zox_tst_jframe_spawn(world, t);
            zox_link(world, t->player, CharacterLink, t->character);
            zox_remove(t->character, SaveIdentify);     // its ID is late
            return 0;
        case 11:
            zox_tst_check(!zox_has(t->character, SaveJournal) && on, "it has no ID yet, its journal doesn't wait for it");
            zox_tst_ask(world, t->character, zox_id(SaveIdentify));
            return 0;
        case 12:
            zox_tst_check(zox_has(t->character, SaveJournal), "it has its ID, it has no journal at the frame's end");
            return 0;
    }
    zox_tst_check(!on, "its journal has begun, and its merge is there");
    return 1;
}

static void zox_tst_journal_frame_check(ecs* world) {
    zox_tst_csave_end(world, &zox_tst_jframe);
}

static void zox_tsts_journal_frame(ecs* world) {
    (void) world;
    zox_tst_add("character_journal_frame", zox_tst_journal_frame_ready, zox_tst_journal_frame_check, 10);
    zox_tst_set_setup("character_journal_frame", NULL, 1);
}
