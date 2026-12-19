// an older realm's player.dat, only read to migrate it to a journal (fun/character_io.c)
typedef struct {
    float3 position;
    float3 euler;
} SaveDataCharacterLegacy;

typedef struct {
    float3 position;
    float3 euler;
    float3 home;
    byte has_home;
} SaveDataCharacter;
