static void zox_tst_wfc_hierarchy_check(ecs* world) {
    const int3 size = { 16, 16, 16 };
    const int3 patch = { 2, 2, 2 };
    const ushort rules = wfc_rule_air_border;
    byte grid[4096] = { 0 }, mask[4096], legacy[4096], off[4096], enabled[4096], replay[4096];
    for (int z = 4; z < 12; z++)
    for (int y = 4; y < 12; y++)
    for (int x = 4; x < 12; x++) grid[int3_array_index2((int3) { x, y, z }, size)] = 1;
    for (int i = 0; i < sizeof(grid); i++) mask[i] = grid[i] ? wfc_required : wfc_blocked;
    const wfc_sample source = { grid, size };
    const wfc_feature_settings features = { 0 };
    const wfc_hierarchy_settings active = { 3, 2, 75, 35 };
    const wfc_hierarchy_settings disabled = { 0 };
    wfc_measurement plain = { 0 }, multiple = { 0 };
    const byte before = wfc_generate_configured(&source, 1, legacy, size, 29, rules, patch, 0, NULL, mask, features);
    const byte same = wfc_generate_hierarchical(&source, 1, off, size, 29, rules, patch, 0, &plain, mask, features, disabled);
    zox_tst_check(before && same && !memcmp(legacy, off, sizeof(off)) && !plain.hierarchy_solved,
        "disabled generation must keep the legacy output and skip all coarse solves");
    const byte made = wfc_generate_hierarchical(&source, 1, enabled, size, 29, rules, patch, 0, &multiple, mask, features, active);
    const byte again = wfc_generate_hierarchical(&source, 1, replay, size, 29, rules, patch, 0, NULL, mask, features, active);
    zox_tst_check(made && multiple.hierarchy_solved == 2 && !multiple.hierarchy_skipped,
        "three levels must solve two coarse lattices before producing the final grid");
    zox_tst_check(made && again && !memcmp(enabled, replay, sizeof(enabled)), "hierarchical generation must replay exactly");
    zox_tst_check(made && !memcmp(grid, enabled, sizeof(enabled)), "parent preferences must respect the hard mask");
    mask[0] = wfc_required | wfc_blocked;
    wfc_measurement impossible = { 0 };
    zox_tst_check(!wfc_generate_hierarchical(&source, 1, enabled, size, 29, rules, patch, 0, &impossible, mask, features, active) &&
        !impossible.attempts, "contradictory shape constraints must reject all levels");
}
