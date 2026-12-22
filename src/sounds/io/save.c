// writes mono float samples as a .wav; 0 if it couldn't
byte save_wav(const char* path, const float* samples, uint length) {
    FILE* file = fopen(path, "wb");
    if (!file) {
        return 0;
    }
    const uint32_t data_size = length * sizeof(float);
    const uint32_t riff_size = 36 + data_size;
    const uint32_t fmt_size = 16;
    const uint16_t format = 3;   // ieee float
    const uint16_t channels = 1;
    const uint32_t rate = sound_sample_rate;
    const uint32_t byte_rate = rate * sizeof(float);
    const uint16_t block_align = sizeof(float);
    const uint16_t bits = 32;
    fwrite("RIFF", 1, 4, file);
    fwrite(&riff_size, 4, 1, file);
    fwrite("WAVEfmt ", 1, 8, file);
    fwrite(&fmt_size, 4, 1, file);
    fwrite(&format, 2, 1, file);
    fwrite(&channels, 2, 1, file);
    fwrite(&rate, 4, 1, file);
    fwrite(&byte_rate, 4, 1, file);
    fwrite(&block_align, 2, 1, file);
    fwrite(&bits, 2, 1, file);
    fwrite("data", 1, 4, file);
    fwrite(&data_size, 4, 1, file);
    const byte written = fwrite(samples, sizeof(float), length, file) == length;
    return fclose(file) == 0 && written;
}
