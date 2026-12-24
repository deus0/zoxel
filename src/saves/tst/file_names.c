// tst: file_names, names taken from paths (pathing/fun/directory.c, dir.c, path.c)
//  - get_folder_name gives the last part of a path, a trailing slash or none, empty or NULL gives NULL
//  - get_filename gives the file part, keeping or dropping its extension
//  - join_paths joins two parts with one slash
//  - run: bash bsh/tst.sh file_names
static byte zox_tst_file_names_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_file_names_check(ecs* world) {
    (void) world;
    char* s;
    s = get_folder_name("a/b/c");
    zox_tst_check(s && !strcmp(s, "c"), "get_folder_name(\"a/b/c\") gave [%s]", s ? s : "(null)");
    free(s);
    s = get_folder_name("a/b/c/");
    zox_tst_check(s && !strcmp(s, "c"), "get_folder_name(\"a/b/c/\") gave [%s]", s ? s : "(null)");
    free(s);
    s = get_folder_name("c");
    zox_tst_check(s && !strcmp(s, "c"), "get_folder_name(\"c\") gave [%s]", s ? s : "(null)");
    free(s);
    s = get_folder_name("");
    zox_tst_check(s == NULL, "get_folder_name(\"\") gave [%s]", s ? s : "(null)");
    free(s);
    s = get_folder_name(NULL);
    zox_tst_check(s == NULL, "get_folder_name(NULL) gave a string");
    free(s);
    s = get_filename("a/b/c.txt", 1);
    zox_tst_check(s && !strcmp(s, "c.txt"), "get_filename(\"a/b/c.txt\", 1) gave [%s]", s ? s : "(null)");
    free(s);
    s = get_filename("a/b/c.txt", 0);
    zox_tst_check(s && !strcmp(s, "c"), "get_filename(\"a/b/c.txt\", 0) gave [%s]", s ? s : "(null)");
    free(s);
    s = get_filename("c", 0);
    zox_tst_check(s && !strcmp(s, "c"), "get_filename(\"c\", 0) gave [%s]", s ? s : "(null)");
    free(s);
    s = get_filename("a/b.c/d", 0);
    zox_tst_check(s && !strcmp(s, "d"), "get_filename(\"a/b.c/d\", 0) gave [%s]", s ? s : "(null)");
    free(s);
    s = join_paths("a", "b");
    zox_tst_check(s && !strcmp(s, "a/b"), "join_paths(\"a\", \"b\") gave [%s]", s ? s : "(null)");
    free(s);
    s = join_paths("a/", "b");
    zox_tst_check(s && !strcmp(s, "a/b"), "join_paths(\"a/\", \"b\") gave [%s]", s ? s : "(null)");
    free(s);
}
