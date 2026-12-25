// the sounds of tests, to listen to: written only when asked, nothing reads them (bash bsh/tool.sh listen <test>)
//  - zox_tst_listen=<folder>: where to
byte zox_tst_listening(void) {
    const char* folder = getenv("zox_tst_listen");
    return folder && folder[0];
}

void zox_tst_listen_wav(const char* name, const float* samples, uint length) {
    if (!zox_tst_listening()) {
        return;
    }
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", getenv("zox_tst_listen"), name);
    zox_tst_check(save_wav(path, samples, length), "couldn't write [%s]", path);
}
