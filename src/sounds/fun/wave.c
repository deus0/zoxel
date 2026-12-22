// a drawn waveform's column x of width, over count samples (step apart): its lowest and highest, half a column over each
//  side so they join and a tone's edge is even (the editor's sound nodes, bsh/tools/wav_check.c)
static inline void wave_column(const float* samples, int step, int count, int x, int width, float* low, float* high) {
    const double column = (double) count / width;
    const int first = (int) ((x - 0.5) * column), last = (int) ((x + 1.5) * column);
    const int begin = first < 0 ? 0 : first, end = last < count ? last : count - 1;
    *low = *high = samples[begin * step];
    for (int i = begin; i <= end; i++) {
        *low = fminf(*low, samples[i * step]);
        *high = fmaxf(*high, samples[i * step]);
    }
}
