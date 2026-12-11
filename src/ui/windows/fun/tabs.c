#define window_tabs_max 16
#define window_tabs_margin (4 * ui_scale)
#define window_tab_padding ((byte2) { 6 * ui_scale, 3 * ui_scale })

// a tab strip's buttons across its width (ins/tabs.c as it spawns, sys/layout.c as its window resizes): one font for
//  them all, the most that fits (at most full), the buttons spaced evenly by their widths
//  - characters: each tab's name's; centres: each button's from the strip's left edge; widths: each button's
//  - returns the font
static inline byte window_tabs_spread(int width, byte count, const int* characters, byte full, byte2 padding,
    int* centres, int* widths)
{
    int total = 0;
    for (byte t = 0; t < count; t++) {
        total += characters[t];
    }
    const int fixed = count * padding.x * 2 + (count + 1) * window_tabs_margin;
    byte font = full;
    if (total && total * font + fixed > width) {
        font = (byte) int_max(4, (width - fixed) / total);
    }
    int buttons = 0;
    for (byte t = 0; t < count; t++) {
        widths[t] = characters[t] * font + padding.x * 2;
        buttons += widths[t];
    }
    const int gap = (width - buttons) / (count + 1);
    int x = gap;
    for (byte t = 0; t < count; t++) {
        centres[t] = x + widths[t] / 2;
        x += widths[t] + gap;
    }
    return font;
}
