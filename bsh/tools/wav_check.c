// wav files checked by their samples (bsh/tools/wav_check.sh): what can't be heard from a test's log
//  - broken: a sample not a number, clipped (at or past full), a hole (exact silence cut into sound)
//  - to listen to: an offset from 0, clicks (a jump far past the sound around it), a cut start or end, all silent
//  - --png: its waveform drawn beside it
//  - --raw <rate> <channels>: a file of bare floats (what sdl's disk driver records), written as a .wav beside it too
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define full 0.9999f            // clipped from here
#define hole_seconds 0.003f     // exact silence at least this long, sound on both its sides (a square wave has shorter)
#define loud 0.02f              // sound, not a tail
#define click_window 64         // samples each side a jump is measured against
#define click_least 0.08f
#define click_times 12.0f
#define shown_most 5

// the engine's own png writer
typedef uint8_t byte;
typedef unsigned int uint;
typedef struct { byte r, g, b, a; } color;
#include "../../src/graphics/fun/png.c"

typedef struct {
    float* values;      // interleaved
    long frames;
    int rate, channels;
} Wav;

static uint32_t read_u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }
static uint16_t read_u16(const uint8_t* p) { return p[0] | p[1] << 8; }

static uint8_t* read_file(const char* path, long* size) {
    FILE* file = fopen(path, "rb");
    if (!file) return NULL;
    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    rewind(file);
    uint8_t* data = malloc(*size + 1);
    const long got = fread(data, 1, *size, file);
    fclose(file);
    if (got != *size) { free(data); return NULL; }
    return data;
}

// 16, 24 and 32 bit whole samples, and floats
static const char* parse_wav(const uint8_t* data, long size, Wav* wav) {
    if (size < 12 || memcmp(data, "RIFF", 4) || memcmp(data + 8, "WAVE", 4)) return "not a wav";
    int format = 0, bits = 0;
    for (long at = 12; at + 8 <= size;) {
        long length = read_u32(data + at + 4);
        const uint8_t* chunk = data + at + 8;
        if (length > size - at - 8) length = size - at - 8;
        if (!memcmp(data + at, "fmt ", 4) && length >= 16) {
            format = read_u16(chunk);
            wav->channels = read_u16(chunk + 2);
            wav->rate = read_u32(chunk + 4);
            bits = read_u16(chunk + 14);
            if (format == 0xFFFE && length >= 26) format = read_u16(chunk + 24);
        } else if (!memcmp(data + at, "data", 4)) {
            const int bytes = bits / 8;
            if (!wav->channels || !wav->rate || !((format == 3 && bits == 32) || (format == 1 && bytes >= 2 && bytes <= 4)))
                return "a format not read here";
            wav->frames = length / (bytes * wav->channels);
            wav->values = malloc((wav->frames * wav->channels + 1) * sizeof(float));
            for (long i = 0; i < wav->frames * wav->channels; i++) {
                const uint8_t* p = chunk + i * bytes;
                if (format == 3) memcpy(&wav->values[i], p, 4);
                else if (bytes == 2) wav->values[i] = (int16_t) read_u16(p) / 32768.0f;
                else if (bytes == 3) wav->values[i] = (int32_t) ((uint32_t) (p[0] | p[1] << 8 | p[2] << 16) << 8) / 2147483648.0f;
                else wav->values[i] = (int32_t) read_u32(p) / 2147483648.0f;
            }
            return NULL;
        }
        at += 8 + length + (length & 1);
    }
    return "no samples";
}

static void write_wav(const char* path, const Wav* wav) {
    FILE* file = fopen(path, "wb");
    if (!file) return;
    const uint32_t size = wav->frames * wav->channels * 4, riff = 36 + size, fmt = 16, rate = wav->rate;
    const uint32_t byte_rate = rate * wav->channels * 4;
    const uint16_t format = 3, channels = wav->channels, align = wav->channels * 4, bits = 32;
    fwrite("RIFF", 1, 4, file); fwrite(&riff, 4, 1, file); fwrite("WAVEfmt ", 1, 8, file); fwrite(&fmt, 4, 1, file);
    fwrite(&format, 2, 1, file); fwrite(&channels, 2, 1, file); fwrite(&rate, 4, 1, file); fwrite(&byte_rate, 4, 1, file);
    fwrite(&align, 2, 1, file); fwrite(&bits, 2, 1, file); fwrite("data", 1, 4, file); fwrite(&size, 4, 1, file);
    fwrite(wav->values, 4, wav->frames * wav->channels, file);
    fclose(file);
}

typedef struct { long count; float at[shown_most]; } Found;

static void found(Found* f, long frame, int rate) {
    if (f->count < shown_most) f->at[f->count] = (float) frame / rate;
    f->count++;
}

static void print_found(const char* what, const Found* f) {
    if (!f->count) return;
    printf("  %s [%li] at", what, f->count);
    for (long i = 0; i < f->count && i < shown_most; i++) printf(" %.3fs", f->at[i]);
    printf(f->count > shown_most ? " ..\n" : "\n");
}

// its waveform beside it (<file>.png): the whole of it above, its shape close up below, a hundredth of a second from its
//  middle; the first channel
#define picture_width 960
#define picture_half 160
static byte draw(const char* wav_path, const Wav* wav) {
    static byte rgb[2 * picture_half * picture_width * 3];
    for (int i = 0; i < 2 * picture_half * picture_width; i++) {
        const int y = i / picture_width % picture_half;
        const byte line = y == picture_half / 2 ? 70 : y == 0 ? 50 : 24;
        rgb[3 * i] = rgb[3 * i + 1] = line;
        rgb[3 * i + 2] = line + 8;
    }
    float peak = 1;     // past full: scaled to fit
    for (long i = 0; i < wav->frames; i++) peak = fmaxf(peak, fabsf(wav->values[i * wav->channels]));
    const long close = wav->rate / 100 < wav->frames ? wav->rate / 100 : wav->frames;
    for (int part = 0; part < 2; part++) {
        const long from = part ? (wav->frames - close) / 2 : 0, count = part ? close : wav->frames;
        float last = 0;
        for (int x = 0; x < picture_width && count; x++) {
            const long begin = from + count * x / picture_width;
            const long end = from + count * (x + 1) / picture_width;
            float low = wav->values[begin * wav->channels], high = low;
            for (long i = begin; i < end; i++) {
                low = fminf(low, wav->values[i * wav->channels]);
                high = fmaxf(high, wav->values[i * wav->channels]);
            }
            // joined to the column before
            const float next = high;
            low = x ? fminf(low, last) : low;
            high = x ? fmaxf(high, last) : high;
            last = next;
            const int top = (int) ((1 - fminf(high / peak, 1)) * (picture_half - 1) / 2);
            const int bottom = (int) ((1 - fmaxf(low / peak, -1)) * (picture_half - 1) / 2);
            for (int y = top; y <= bottom; y++) {
                byte* pixel = rgb + 3 * ((part * picture_half + y) * picture_width + x);
                pixel[0] = part ? 255 : 120;
                pixel[1] = part ? 190 : 200;
                pixel[2] = part ? 90 : 255;
            }
        }
    }
    char path[4096];
    snprintf(path, sizeof(path), "%s", wav_path);
    char* end = strrchr(path, '.');
    if (!end || end + 5 > path + sizeof(path)) return 0;
    strcpy(end, ".png");
    return zox_save_png(path, rgb, picture_width, 2 * picture_half);
}

// returns 1 if it's broken
static int check(const char* path, const Wav* wav) {
    long bad = 0, clipped = 0, silent = 0;
    double squares = 0;
    float peak = 0, offset_most = 0, cut_start = 0, cut_end = 0;
    Found holes = { 0 }, clicks = { 0 };
    const long n = wav->frames, hole_least = (long) (hole_seconds * wav->rate);
    for (int c = 0; c < wav->channels; c++) {
        const float* v = wav->values + c;
        const int step = wav->channels;
        double channel_sum = 0;
        long zeros = 0, last_click = -wav->rate;
        for (long i = 0; i < n; i++) {
            const float x = v[i * step];
            if (!isfinite(x)) { bad++; continue; }
            const float size = fabsf(x);
            peak = fmaxf(peak, size);
            clipped += size >= full;
            silent += size < 0.0001f;
            channel_sum += x;
            squares += (double) x * x;
            // a hole: sound right before the zeros and right after them
            if (x == 0) {
                zeros++;
            } else {
                if (zeros >= hole_least && zeros < i && size > loud && fabsf(v[(i - zeros - 1) * step]) > loud)
                    found(&holes, i - zeros, wav->rate);
                zeros = 0;
            }
        }
        offset_most = fmaxf(offset_most, n ? fabs(channel_sum / n) : 0);
        if (n) {
            cut_start = fmaxf(cut_start, fabsf(v[0]));
            cut_end = fmaxf(cut_end, fabsf(v[(n - 1) * step]));
        }
        // a click: the jump off the line through the two samples before, against those around it
#define bend(i) fabsf(v[(i) * step] - 2 * v[((i) - 1) * step] + v[((i) - 2) * step])
        double around = 0;
        const long width = 2 * click_window;
        for (long i = 2; i < n; i++) {
            around += bend(i);
            if (i >= width + 2) around -= bend(i - width);
            const long at = i - click_window;
            if (at < width) continue;
            const float jump = bend(at);
            // its own bend is in three samples: left out
            const float rest = (around - jump - bend(at - 1) - bend(at + 1)) / (width - 3);
            if (jump > click_least && jump > click_times * rest && at - last_click > wav->rate / 100) {
                found(&clicks, at, wav->rate);
                last_click = at;
            }
        }
    }
    const long total = n * wav->channels;
    const byte broken = bad || clipped || holes.count;
    const byte listen = !total || silent == total || offset_most > 0.02f || clicks.count || cut_start > loud || cut_end > loud;
    printf("%-7s %s: %.2fs, %i channels at %i, peak %.2f, level %.3f, silent %.0f%%\n",
        broken ? "BROKEN" : listen ? "listen" : "ok", path, (double) n / wav->rate, wav->channels, wav->rate, peak,
        total ? sqrt(squares / total) : 0, total ? 100.0 * silent / total : 100);
    if (bad) printf("  not a number [%li]\n", bad);
    if (clipped) printf("  clipped [%li] samples\n", clipped);
    if (offset_most > 0.02f) printf("  offset from 0 [%.3f]\n", offset_most);
    print_found("holes", &holes);
    print_found("clicks", &clicks);
    if (cut_start > loud) printf("  starts cut, at [%.2f]\n", cut_start);
    if (cut_end > loud) printf("  ends cut, at [%.2f]\n", cut_end);
    return broken;
}

int main(int argc, char** argv) {
    int rate = 0, channels = 0, broken = 0, first = 1, png = 0;
    if (argc > 1 && !strcmp(argv[1], "--png")) {
        png = 1;
        first = 2;
    }
    if (argc > 3 && !strcmp(argv[1], "--raw")) {
        rate = atoi(argv[2]);
        channels = atoi(argv[3]);
        first = 4;
        if (rate <= 0 || channels <= 0) { fprintf(stderr, "!! --raw <rate> <channels>\n"); return 2; }
    }
    for (int i = first; i < argc; i++) {
        long size = 0;
        uint8_t* data = read_file(argv[i], &size);
        Wav wav = { 0 };
        const char* error = data ? NULL : "can't be read";
        if (data && rate) {
            wav = (Wav) { .values = malloc(size + 4), .frames = size / (4 * channels), .rate = rate, .channels = channels };
            memcpy(wav.values, data, wav.frames * channels * 4);
            char path[4096];
            snprintf(path, sizeof(path), "%s.wav", argv[i]);
            write_wav(path, &wav);
        } else if (data) {
            error = parse_wav(data, size, &wav);
        }
        if (error) {
            printf("BROKEN  %s: %s\n", argv[i], error);
            broken++;
        } else {
            broken += check(argv[i], &wav);
            if (png && !draw(argv[i], &wav)) {
                printf("  no picture\n");
                broken++;
            }
        }
        free(wav.values);
        free(data);
    }
    return broken > 0;
}
