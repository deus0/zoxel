typedef struct {
    const char *value;
    int length;
} string_data;

string_data new_string_data(const char *value) {
    return (string_data) { .value = value, .length = strlen(value) };
}

string_data new_string_data_clone(const char *value) {
    size_t length = strlen(value);
    char* new_value = (char*) zox_malloc(length + 1); // Allocate memory for the new string
    if (!new_value) {
        return (string_data) {
            .value = NULL,
            .length = 0
        };
    }
    memcpy(new_value, value, length);
    new_value[length] = '\0'; // Null-terminate the new string
    return (string_data) {
        .value = new_value,
        .length = length
    };
}
