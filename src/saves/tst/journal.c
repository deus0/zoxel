static byte zox_tst_read_frame(FILE* file, const byte* expected, size_t count) {
    byte* data;
    size_t length;
    const enum save_frame_result status = save_frame_read(file, &data, &length);
    const byte matches = status == save_frame_ready && length == count &&
        !memcmp(data, expected, count);
    free(data);
    return matches;
}

static void zox_tst_save_journal_check(ecs* world) {
    (void) world;
    FILE* file = tmpfile();
    zox_tst_check(file != NULL, "could not open a temporary save journal");
    if (!file) return;

    const byte first[] = { 1, 2, 3 };
    const byte next[] = { 0, 255, 7, 9 };
    zox_tst_check(save_frame_write(file, first, sizeof(first)), "could not write the first frame");
    const long end = ftell(file);
    zox_tst_check(end == save_frame_header_size + sizeof(first), "incorrect first frame length");
    zox_tst_check(save_frame_write(file, next, sizeof(next)), "could not append a second frame");
    rewind(file);
    zox_tst_check(zox_tst_read_frame(file, first, sizeof(first)), "first frame changed after appending");
    zox_tst_check(zox_tst_read_frame(file, next, sizeof(next)), "second frame did not round trip");
    byte* data;
    size_t length;
    zox_tst_check(save_frame_read(file, &data, &length) == save_frame_end, "clean EOF was not recognized");
    free(data);

    // A partially written transaction must never reach replay.
    const long interrupted = end + save_frame_header_size + 1;
    zox_tst_check(save_frame_discard_tail(file, interrupted), "could not simulate an interrupted write");
    rewind(file);
    zox_tst_check(zox_tst_read_frame(file, first, sizeof(first)), "interrupted append damaged committed bytes");
    zox_tst_check(save_frame_read(file, &data, &length) == save_frame_incomplete && !data && !length,
        "a partial frame reached replay");
    free(data);
    zox_tst_check(save_journal_resume(file) && ftell(file) == end && save_frame_write(file, next, sizeof(next)),
        "could not append after recovering the journal");
    rewind(file);
    zox_tst_check(zox_tst_read_frame(file, first, sizeof(first)) && zox_tst_read_frame(file, next, sizeof(next)),
        "recovery lost a committed frame");

    zox_tst_check(!fseek(file, end + save_frame_header_size, SEEK_SET) &&
        fputc(42, file) != EOF && !fflush(file), "could not corrupt the second frame fixture");
    zox_tst_check(!fseek(file, end, SEEK_SET) &&
        save_frame_read(file, &data, &length) == save_frame_invalid && !data && !length,
        "a corrupt frame reached replay");
    free(data);
    zox_tst_check(!fseek(file, end + 4, SEEK_SET) && fputc(255, file) != EOF && !fflush(file),
        "could not corrupt the frame length");
    zox_tst_check(!fseek(file, end, SEEK_SET) &&
        save_frame_read(file, &data, &length) == save_frame_invalid && !data && !length,
        "a corrupt length was misclassified as an interrupted append");
    free(data);
    zox_tst_check(!save_journal_resume(file) && !fseek(file, 0, SEEK_END) &&
        ftell(file) == end + save_frame_header_size + (long) sizeof(next),
        "resuming a corrupt journal altered its committed bytes");
    fclose(file);
}
