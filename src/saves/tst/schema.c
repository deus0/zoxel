static void zox_tst_save_tree_schema_check(ecs* world) {
    FILE* file = tmpfile();
    FILE* truncated = tmpfile();
    zox_tst_check(file && truncated, "could not open schema fixtures");
    if (file && truncated) {
        const ulong id = UINT64_C(0x52427b9a93138e26);
        const char unknown[] = "saves.UnknownField";
        const SaveTestInt value = { 83 };
        const SaveTestUint retired = { 250 };
        const byte obsolete[] = { 1, 2, 3 };
        const byte wrong_type[] = { 8, 4, 0, 0, 0, 99, 0, 0, 0 };
        save_tree_buffer fixture = { 0 };
        const byte prefix = save_tree_put_id(&fixture, id) &&
            save_tree_put_id(&fixture, 0) && save_tree_put_byte(&fixture, 0) &&
            save_tree_put_byte(&fixture, save_tree_value) &&
            save_tree_put_byte(&fixture, sizeof(unknown) - 1) &&
            save_tree_put(&fixture, unknown, sizeof(unknown) - 1) &&
            save_tree_put_byte(&fixture, sizeof(obsolete)) &&
            save_tree_put(&fixture, obsolete, sizeof(obsolete));
        const byte broken = prefix && save_frame_write(truncated, fixture.data, fixture.length - 1);
        const byte complete = prefix &&
            save_tree_put_byte(&fixture, save_tree_value) &&
            save_tree_put_path(world, &fixture, zox_id(SaveTestInt)) &&
            save_tree_put_byte(&fixture, sizeof(obsolete)) &&
            save_tree_put(&fixture, obsolete, sizeof(obsolete)) &&
            save_tree_put_byte(&fixture, save_tree_value) &&
            save_tree_put_path(world, &fixture, zox_id(SaveTestUint)) &&
            save_tree_put_byte(&fixture, sizeof(retired)) &&
            save_tree_put(&fixture, &retired, sizeof(retired)) &&
            save_tree_put_byte(&fixture, save_tree_value) &&
            save_tree_put_path(world, &fixture, zox_id(SaveTestInt)) &&
            save_tree_put_byte(&fixture, sizeof(value)) &&
            save_tree_put(&fixture, &value, sizeof(value)) &&
            save_tree_put_byte(&fixture, save_tree_typed_value) &&
            save_tree_put_path(world, &fixture, zox_id(SaveTestInt)) &&
            save_tree_put(&fixture, wrong_type, sizeof(wrong_type)) &&
            save_tree_put_byte(&fixture, save_tree_end) &&
            save_frame_write(file, fixture.data, fixture.length);
        free(fixture.data);
        zox_remove(zox_id(SaveTestUint), Saved);
        rewind(file);
        const entity loaded = complete ? save_tree_read(world, file) : 0;
        zox_tst_check(loaded && zox_has(loaded, SaveTestInt) &&
            zox_getv(loaded, SaveTestInt) == 83 && !zox_has(loaded, SaveTestUint),
            "unknown or incompatible data prevented reading a later known field");
        if (loaded) zox_delete(loaded);
        rewind(truncated);
        zox_tst_check(broken && !save_tree_read(world, truncated) && !resolve_entity_id(world, id),
            "truncated unknown data was accepted or left a partial tree");
        zox_add(zox_id(SaveTestUint), Saved);
    }
    if (truncated) fclose(truncated);
    if (file) fclose(file);
}
