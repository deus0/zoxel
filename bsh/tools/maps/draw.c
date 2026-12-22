// A picture drawn on, with words in the engine's own line font (src/ui/glyphs/fun/default.c)
typedef struct { byte x, y; } byte2;
#include "../../../src/ui/glyphs/fun/default.c"

typedef struct {
    int2 size;
    byte* rgb;
} Canvas;

typedef struct {
    char letter;
    const byte2* points;    // a line's two ends each, in 256 x 256 from the bottom
    int count;
} Glyph;

#define glyph(letter, points) { letter, points, sizeof(points) / sizeof(byte2) }
static const Glyph glyphs[] = {
    glyph('a', font_lower_a), glyph('b', font_lower_b), glyph('c', font_lower_c), glyph('d', font_lower_d), glyph('e', font_lower_e),
    glyph('f', font_lower_f), glyph('g', font_lower_g), glyph('h', font_lower_h), glyph('i', font_lower_i), glyph('j', font_lower_j),
    glyph('k', font_lower_k), glyph('l', font_lower_l), glyph('m', font_lower_m), glyph('n', font_lower_n), glyph('o', font_lower_o),
    glyph('p', font_lower_p), glyph('q', font_lower_q), glyph('r', font_lower_r), glyph('s', font_lower_s), glyph('t', font_lower_t),
    glyph('u', font_lower_u), glyph('v', font_lower_v), glyph('w', font_lower_w), glyph('x', font_lower_x), glyph('y', font_lower_y),
    glyph('z', font_lower_z), glyph('0', number_0), glyph('1', number_1), glyph('2', number_2), glyph('3', number_3), glyph('4', number_4),
    glyph('5', number_5), glyph('6', number_6), glyph('7', number_7), glyph('8', number_8), glyph('9', number_9), glyph('-', font_minus),
    glyph('+', font_plus), glyph('%', font_percentage), glyph(',', font_comma), glyph('.', font_full_stop), glyph('_', font_underscore),
};

static Canvas make_canvas(int width, int height, color c) {
    Canvas canvas = { { width, height }, malloc((size_t) width * height * 3) };
    for (size_t i = 0; i < (size_t) width * height; i++) memcpy(&canvas.rgb[i * 3], &c, 3);
    return canvas;
}

static void draw_dot(Canvas* canvas, int x, int y, color c) {
    if (x >= 0 && y >= 0 && x < canvas->size.x && y < canvas->size.y) memcpy(&canvas->rgb[((size_t) y * canvas->size.x + x) * 3], &c, 3);
}

static void draw_rect(Canvas* canvas, int x, int y, int width, int height, color c) {
    for (int py = y; py < y + height; py++) for (int px = x; px < x + width; px++) draw_dot(canvas, px, py, c);
}

static void draw_map(Canvas* canvas, int x, int y, const Map* map) {
    for (int py = 0; py < map->size.y; py++) for (int px = 0; px < map->size.x; px++) {
        const uint c = map->cells[(size_t) py * map->size.x + px];
        draw_dot(canvas, x + px, y + py, (color) { c >> 16, c >> 8, c, 255 });
    }
}

// words size pixels high from their top left, returns where they end
static int draw_text(Canvas* canvas, int x, int y, int size, color c, const char* text) {
    const int thick = 1 + size / 16;
    for (; *text; text++, x += size * 3 / 4) {
        const char letter = *text >= 'A' && *text <= 'Z' ? *text + 'a' - 'A' : *text;
        for (int g = 0; g < (int) (sizeof(glyphs) / sizeof(Glyph)); g++) {
            for (int i = 0; glyphs[g].letter == letter && i + 1 < glyphs[g].count; i += 2) {
                const byte2 a = glyphs[g].points[i], b = glyphs[g].points[i + 1];
                for (int k = 0; k <= size * 2; k++) {
                    const float t = k / (size * 2.0f), gx = a.x + (b.x - a.x) * t, gy = a.y + (b.y - a.y) * t;
                    draw_rect(canvas, x + gx * size * 0.8f / 256, y + size - gy * size * 1.2f / 256, thick, thick, c);
                }
            }
        }
    }
    return x;
}

static int save_canvas(const Canvas* canvas, const char* folder, const char* name) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    const int saved = zox_save_png(path, canvas->rgb, canvas->size.x, canvas->size.y);
    if (!saved) fprintf(stderr, "!! couldn't write [%s]\n", path);
    return saved;
}

#define side_left 56        // for the heights beside it
#define side_top 26         // for its title, and a row each of its labels
#define side_text 14

// the land from the side, a column a step and a row a block: at says a block's colour. A line every 8 blocks up, heights
//  every 16 and at the sea, distances under it. Returns the canvas, its first column at side_left
typedef struct {
    int count, low, high;   // columns, and the blocks from low to high
    int pixels;             // a block
    int step_blocks;        // from a column to the next
    int rows;               // of labels over it
} Side;

static int side_y(const Side* s, int y) {
    return side_top + s->rows * side_text * 3 / 2 + (s->high - y) * s->pixels;
}

static Canvas draw_side_view(const Side* s, const char* title, color (*at)(const void* land, int i, int y), const void* land) {
    const color words = { 200, 205, 210, 255 };
    Canvas canvas = make_canvas(side_left + s->count * s->pixels + 16, side_y(s, s->low - 1) + side_text * 2, (color) { 24, 26, 30, 255 });
    char text[64];
    draw_text(&canvas, 4, 4, side_text, (color) { 255, 255, 255, 255 }, title);
    for (int y = s->low; y <= s->high; y++) {
        const int by = y % 8 ? 0 : y ? 18 : 60, py = side_y(s, y);
        for (int i = 0; i < s->count; i++) {
            const color c = at(land, i, y);
            draw_rect(&canvas, side_left + i * s->pixels, py, s->pixels, s->pixels, c);
            if (by) draw_rect(&canvas, side_left + i * s->pixels, py, s->pixels, 1, (color) { c.r > by ? c.r - by : 0, c.g > by ? c.g - by : 0,
                c.b > by ? c.b - by : 0, 255 });
        }
        if (y % 16) continue;
        snprintf(text, sizeof(text), "%d", y);
        draw_text(&canvas, 4, py - side_text / 2, side_text, words, text);
    }
    for (int i = 0, last = -1000; i < s->count; i++) {
        const int x = side_left + i * s->pixels;
        if (i * s->step_blocks % 64 >= s->step_blocks || x < last) continue;
        snprintf(text, sizeof(text), "%d", i * s->step_blocks);
        last = draw_text(&canvas, x, side_y(s, s->low - 1) + 4, side_text, words, text) + side_text;
        draw_rect(&canvas, x, side_y(s, s->low - 1), 1, 4, words);
    }
    return canvas;
}
