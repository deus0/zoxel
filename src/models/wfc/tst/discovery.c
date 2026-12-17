static void zox_tst_wfc_discovery_check(ecs* world) {
    const int3 size = { 9, 7, 7 };
    byte grid[9 * 7 * 7] = { 0 };
    for (int z = 2; z <= 4; z++)
    for (int y = 1; y <= 3; y++)
    for (int x = 2; x <= 6; x++) {
        grid[int3_array_index2((int3) { x, y, z }, size)] = 1;
    }
    const int left = int3_array_index2((int3) { 2, 5, 3 }, size);
    const int right = int3_array_index2((int3) { 6, 5, 3 }, size);
    const int interior = int3_array_index2((int3) { 4, 2, 3 }, size);
    const wfc_sample sample = { grid, size };
    wfc_discovery plain = wfc_discover(sample, 3, 55);
    zox_tst_check(plain.cells && !plain.cells[left].score, "air at a former tip must not be discovered");
    free(plain.cells);

    grid[left] = grid[right] = 1;
    grid[left - size.x] = grid[right - size.x] = 1;
    const int accent = int3_array_index2((int3) { 4, 3, 3 }, size);
    grid[accent] = 2;
    wfc_discovery found = wfc_discover(sample, 3, 55);
    wfc_discovery repeated = wfc_discover(sample, 3, 55);
    if (found.cells && repeated.cells) {
        zox_tst_check(found.cells[left].flags & wfc_feature_protrusion, "same-material tip must be discovered");
        zox_tst_check(found.symmetry[0] == 100 && (found.cells[left].flags & wfc_feature_mirrored),
            "the two tips must be identified as mirrored");
        const wfc_feature_cell stem = found.cells[left - size.x];
        zox_tst_check((stem.flags & wfc_feature_bridge) && stem.support == ((1 << 2) | (1 << 3)),
            "the thin stem must record its two opposite supports");
        zox_tst_check((found.cells[left].mirror_axes & 1) && found.cells[left].cluster == found.cells[right].cluster,
            "paired sites must retain their reflected axis and connected material group");
        zox_tst_check(found.cells[accent].flags & wfc_feature_material, "the small surface material must be discovered");
        zox_tst_check(!found.cells[interior].score, "a flat solid interior must not be a feature");
        zox_tst_check(found.count == repeated.count &&
            !memcmp(found.cells, repeated.cells, sizeof(grid) * sizeof(*found.cells)), "discovery must be deterministic");
    } else {
        zox_tst_check(0, "feature analysis allocated no result");
    }
    free(found.cells);
    free(repeated.cells);

    byte legacy[sizeof(grid)], disabled[sizeof(grid)], enabled[sizeof(grid)], replay[sizeof(grid)];
    const int3 patch = { 2, 2, 2 };
    const wfc_feature_settings off = { 0, 3, 55, 65, 35 };
    const wfc_feature_settings on = { 65, 3, 55, 65, 35 };
    const ushort rules = wfc_rule_air_border | wfc_rule_shaped;
    const byte made = wfc_generate_masked(&sample, 1, legacy, size, 73, rules, patch, 0, NULL, NULL);
    const byte zero = wfc_generate_configured(&sample, 1, disabled, size, 73, rules, patch, 0, NULL, NULL, off);
    zox_tst_check(made && zero && !memcmp(legacy, disabled, sizeof(legacy)),
        "zero discovery strength must produce the legacy output");
    const byte first = wfc_generate_configured(&sample, 1, enabled, size, 73, rules, patch, 0, NULL, NULL, on);
    const byte second = wfc_generate_configured(&sample, 1, replay, size, 73, rules, patch, 0, NULL, NULL, on);
    zox_tst_check(first && second && !memcmp(enabled, replay, sizeof(enabled)), "enabled generation must replay exactly");

    byte projected[sizeof(grid)], mask[sizeof(grid)] = { 0 };
    memcpy(projected, grid, sizeof(grid));
    projected[left] = projected[right] = 0;
    wfc_volume_restore_features(sample, projected, size, NULL, 1, off, 73);
    zox_tst_check(!projected[left] && !projected[right], "disabled discovery must keep the projection");
    mask[right] = wfc_blocked;
    const wfc_feature_settings full = { 100, 3, 55, 100, 0 };
    wfc_volume_restore_features(sample, projected, size, mask, 1, full, 73);
    zox_tst_check(projected[left] == 1 && !projected[right], "supported tips are restored only where the mask allows");
}
