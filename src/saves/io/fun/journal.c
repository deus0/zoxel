#ifdef zox_windows
#include <io.h>
#endif

// A frame is "ZOX1", the length and its complement, the checksum, then the payload.
// All header integers are little-endian.
// Replay exposes a transaction only after its entire payload has been checked.
enum save_frame_result {
    save_frame_invalid = -2,
    save_frame_incomplete = -1,
    save_frame_end = 0,
    save_frame_ready = 1
};

enum {
    save_frame_header_size = 20,
    save_frame_max_size = 64 * 1024 * 1024
};

static ulong save_frame_checksum(const byte* data, size_t length) {
    ulong hash = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < length; i++) {
        hash = (hash ^ data[i]) * UINT64_C(1099511628211);
    }
    return hash;
}

static byte save_frame_write(FILE* file, const byte* data, size_t length) {
    if (!length || length > save_frame_max_size) return 0;
    byte header[save_frame_header_size] = { 'Z', 'O', 'X', '1' };
    const ulong checksum = save_frame_checksum(data, length);
    for (int i = 0; i < 4; i++) {
        header[4 + i] = (byte) (length >> (8 * i));
        header[8 + i] = (byte) ~header[4 + i];
    }
    for (int i = 0; i < 8; i++) header[12 + i] = (byte) (checksum >> (8 * i));
    return fwrite(header, 1, sizeof(header), file) == sizeof(header) &&
        fwrite(data, 1, length, file) == length && fflush(file) == 0;
}

// The caller owns data after save_frame_ready. Other results leave it empty.
static enum save_frame_result save_frame_read(FILE* file, byte** data, size_t* length) {
    *data = NULL;
    *length = 0;
    byte header[save_frame_header_size];
    const size_t read = fread(header, 1, sizeof(header), file);
    if (ferror(file)) return save_frame_invalid;
    if (!read) return save_frame_end;
    if (memcmp(header, "ZOX1", read < 4 ? read : 4)) return save_frame_invalid;
    if (read < sizeof(header)) return save_frame_incomplete;

    uint32_t size = 0;
    ulong checksum = 0;
    for (int i = 0; i < 4; i++) {
        if ((header[4 + i] ^ header[8 + i]) != 255) return save_frame_invalid;
        size |= (uint32_t) header[4 + i] << (8 * i);
    }
    for (int i = 0; i < 8; i++) checksum |= (ulong) header[12 + i] << (8 * i);
    if (!size || size > save_frame_max_size) return save_frame_invalid;
    byte* payload = malloc(size);
    if (!payload) return save_frame_invalid;
    if (fread(payload, 1, size, file) != size) {
        free(payload);
        return ferror(file) ? save_frame_invalid : save_frame_incomplete;
    }
    if (save_frame_checksum(payload, size) != checksum) {
        free(payload);
        return save_frame_invalid;
    }
    *data = payload;
    *length = size;
    return save_frame_ready;
}

// Call only after detecting an incomplete frame, using its starting position.
// The owning Saver must hold exclusive access through recovery and append.
static byte save_frame_discard_tail(FILE* file, long start) {
    if (start < 0 || fseek(file, start, SEEK_SET) != 0) return 0;
#ifdef zox_windows
    return _chsize(_fileno(file), start) == 0;
#else
    return ftruncate(fileno(file), start) == 0;
#endif
}

// Find the committed end of an exclusively owned update stream.
// Discard only a torn final frame. A complete corrupt frame makes the journal unwritable.
byte save_journal_resume(FILE* file) {
    if (!file || fseek(file, 0, SEEK_SET) != 0) return 0;
    for (;;) {
        const long start = ftell(file);
        if (start < 0) return 0;
        byte* data;
        size_t size;
        const enum save_frame_result result = save_frame_read(file, &data, &size);
        free(data);
        if (result == save_frame_invalid) return 0;
        if (result == save_frame_end) return fseek(file, start, SEEK_SET) == 0;
        if (result == save_frame_incomplete) return save_frame_discard_tail(file, start);
    }
}
