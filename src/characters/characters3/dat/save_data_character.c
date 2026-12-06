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

static inline ulong character_hash_bytes(ulong hash, const void* data, size_t size) {
    const byte* bytes = data;
    for (size_t i = 0; i < size; i++) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

// Hash the saved fields, never the struct's uninitialized padding
ulong compute_character_hash(const SaveDataCharacter* data) {
    ulong hash = 2166136261u;
    hash = character_hash_bytes(hash, &data->position, sizeof(data->position));
    hash = character_hash_bytes(hash, &data->euler, sizeof(data->euler));
    hash = character_hash_bytes(hash, &data->home, sizeof(data->home));
    return character_hash_bytes(hash, &data->has_home, sizeof(data->has_home));
}

// Check if the character data needs to be saved
int needs_save(const SaveDataCharacter* current, ulong* prev_hash) {
    ulong new_hash = compute_character_hash(current);
    if (new_hash != *prev_hash) {
        *prev_hash = new_hash; // Update previous hash
        return 1; // Needs saving
    }
    return 0; // No changes
}