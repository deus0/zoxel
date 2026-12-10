


static inline color seed_color(lint *seed, lint shift) {
    *seed += shift;
    byte r = seed_range(*seed, 0, 255);
    *seed += shift;
    byte g = seed_range(*seed, 0, 255);
    *seed += shift;
    byte b = seed_range(*seed, 0, 255);
    return (color) { r, g, b, 255 };
}

static inline color color_mutate(color c, byte m) {
    int dr = (int) c.r + (-m + zox_rand() % (2 * m + 1));
    int dg = (int) c.g + (-m + zox_rand() % (2 * m + 1));
    int db = (int) c.b + (-m + zox_rand() % (2 * m + 1));
    // Clamp to [0, 255]
    c.r = (byte) (dr < 0 ? 0 : (dr > 255 ? 255 : dr));
    c.g = (byte) (dg < 0 ? 0 : (dg > 255 ? 255 : dg));
    c.b = (byte) (db < 0 ? 0 : (db > 255 ? 255 : db));
    return c;
}
