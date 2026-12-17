#if !defined(zox_windows) && !defined(zox_web)
#include <sys/file.h>
#endif

// Locks follow the open file and are released with the owning FileLink.
static FILE* save_journal_open_managed(const char* path, byte create) {
#ifdef zox_web
    // Managed journals require an advisory file lock.
    (void) path;
    (void) create;
    return NULL;
#elif defined(zox_windows)
    const DWORD shares = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
    HANDLE file = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, shares, NULL,
        create ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return NULL;
    OVERLAPPED lock = { 0 };
    if (!LockFileEx(file, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &lock)) {
        CloseHandle(file);
        return NULL;
    }
    HANDLE current = CreateFileA(path, FILE_READ_ATTRIBUTES, shares, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    BY_HANDLE_FILE_INFORMATION opened, named;
    const byte same_file = current != INVALID_HANDLE_VALUE && GetFileInformationByHandle(file, &opened) &&
        GetFileInformationByHandle(current, &named) && opened.dwVolumeSerialNumber == named.dwVolumeSerialNumber &&
        opened.nFileIndexHigh == named.nFileIndexHigh && opened.nFileIndexLow == named.nFileIndexLow;
    if (current != INVALID_HANDLE_VALUE) CloseHandle(current);
    if (!same_file) {
        CloseHandle(file);
        return NULL;
    }
    const int fd = _open_osfhandle((intptr_t) file, _O_RDWR | _O_BINARY);
    if (fd < 0) {
        CloseHandle(file);
        return NULL;
    }
    FILE* stream = _fdopen(fd, "r+b");
    if (!stream) _close(fd);
    return stream;
#else
    const int fd = open(path, O_RDWR | (create ? O_CREAT | O_EXCL : 0), 0600);
    if (fd < 0) return NULL;
    struct stat opened, named;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0 || fstat(fd, &opened) != 0 || stat(path, &named) != 0 ||
        opened.st_dev != named.st_dev || opened.st_ino != named.st_ino) {
        close(fd);
        return NULL;
    }
    FILE* stream = fdopen(fd, "r+b");
    if (!stream) close(fd);
    return stream;
#endif
}
