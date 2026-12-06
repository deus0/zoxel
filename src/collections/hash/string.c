uint get_string_hash(string_data input) {
    if (input.value == NULL || input.length < 0) {
        // Handle error: invalid input
        return 0; // or some other error code
    }
    uint result = 5381; // djb2 initial hash constant
    for (int i = 0; i < input.length; i++) {
        result = ((result << 5) + result) + (uint) input.value[i];
    }
    return result;
}
