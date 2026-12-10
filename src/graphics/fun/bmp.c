// Reads and writes rgb pixels (top row first) as uncompressed bmps: screenshots tests read back (fun/screenshot.c)
//  - writes 24 bit, top down (a negative height); reads 24 or 32 bit, either way up
//  - its headers are textures' too (textures/io: textures loaded and saved as bmps)

#pragma pack(push, 1)
typedef struct {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
} BMPFileHeader;

typedef struct {
    uint32_t biSize;
    int32_t  biWidth;
    int32_t  biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t  biXPelsPerMeter;
    int32_t  biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
} BMPInfoHeader;
#pragma pack(pop)

// returns 1 on success
byte zox_save_bmp(const char* path, const byte* rgb, int2 size) {
    if (!rgb || size.x <= 0 || size.y <= 0) {
        return 0;
    }
    FILE* file = fopen(path, "wb");
    if (!file) {
        return 0;
    }
    const uint row = ((uint) size.x * 3 + 3) / 4 * 4;
    const uint image_size = row * (uint) size.y;
    const BMPFileHeader header = {
        .bfType = 0x4D42,
        .bfSize = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader) + image_size,
        .bfOffBits = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader)
    };
    const BMPInfoHeader info = {
        .biSize = sizeof(BMPInfoHeader),
        .biWidth = size.x,
        .biHeight = -size.y,
        .biPlanes = 1,
        .biBitCount = 24,
        .biSizeImage = image_size
    };
    byte ok = fwrite(&header, sizeof(header), 1, file) == 1 && fwrite(&info, sizeof(info), 1, file) == 1;
    byte* line = calloc(row, 1);
    for (int y = 0; ok && line && y < size.y; y++) {
        const byte* from = &rgb[(size_t) y * size.x * 3];
        for (int x = 0; x < size.x; x++) {
            line[x * 3] = from[x * 3 + 2];
            line[x * 3 + 1] = from[x * 3 + 1];
            line[x * 3 + 2] = from[x * 3];
        }
        ok = fwrite(line, 1, row, file) == row;
    }
    free(line);
    return fclose(file) == 0 && ok && line;
}

// rgb pixels, top row first, free them after; NULL if it isn't an uncompressed 24 or 32 bit bmp
byte* zox_load_bmp(const char* path, int2* size) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    BMPFileHeader header;
    BMPInfoHeader info;
    if (fread(&header, sizeof(header), 1, file) != 1 || fread(&info, sizeof(info), 1, file) != 1 ||
        header.bfType != 0x4D42 || info.biCompression != 0 || (info.biBitCount != 24 && info.biBitCount != 32) ||
        info.biWidth <= 0 || info.biHeight == 0 || fseek(file, header.bfOffBits, SEEK_SET)) {
        fclose(file);
        return NULL;
    }
    const byte top_down = info.biHeight < 0;
    *size = (int2) { info.biWidth, top_down ? -info.biHeight : info.biHeight };
    const uint bytes = info.biBitCount / 8;
    const uint row = ((uint) size->x * bytes + 3) / 4 * 4;
    byte* line = malloc(row);
    byte* rgb = malloc((size_t) size->x * size->y * 3);
    for (int y = 0; line && rgb && y < size->y; y++) {
        if (fread(line, 1, row, file) != row) {
            free(rgb);
            rgb = NULL;
            break;
        }
        byte* to = &rgb[(size_t) (top_down ? y : size->y - 1 - y) * size->x * 3];
        for (int x = 0; x < size->x; x++) {
            to[x * 3] = line[x * bytes + 2];
            to[x * 3 + 1] = line[x * bytes + 1];
            to[x * 3 + 2] = line[x * bytes];
        }
    }
    free(line);
    fclose(file);
    return rgb;
}
