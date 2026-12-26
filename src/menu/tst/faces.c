// tst: menu_faces, the menu's halls as they're drawn: every face their voxels owe is there, inside each chunk and between
//  them (the terrain's own check, terrains/voxel/tst/seams.c, on the mesh as it's drawn)
//  - run: bash bsh/tst.sh menu_faces [--vulkan]
byte zox_tst_menu_faces_ready(ecs* world) {
    const entity realm = zox_tst_mr_realm(world);
    const entity halls = zox_valid(realm) ? zox_get_link(world, realm, TerrainLink) : 0;
    zox_tst_waiting = "the halls to settle";
    if (!zox_valid(halls) || !zox_tst_mr_find_walker(world) || zox_tst_chunks_busy(world, halls)) {
        return 0;
    }
    zox_tst_seam_result result = { 0 };     // their meshes come frames after their voxels
    zox_tst_seam_reset();
    zox_tst_seam_check(world, halls, 0, &result);
    return result.pairs && !result.unready && !result.unknown;
}

void zox_tst_menu_faces_check(ecs* world) {
    const entity halls = zox_get_link(world, zox_tst_mr_realm(world), TerrainLink);
    zox_tst_seam_result result = { 0 };
    zox_tst_seam_reset();
    zox_tst_seam_check(world, halls, 0, &result);
    zox_tst_seam_check_inside(world, halls, &result);
    zox_tst_seam_reset();
    const int3 size = int3_add(int3_sub(menu_chunks_max, menu_chunks_min), int3_one);
    const int borders = 3 * size.x * size.y * size.z - size.x * size.y - size.y * size.z - size.x * size.z;
    zox_log("[tst] [metric] menu_faces [%i] borders, [%i] cells inside owed a face", result.pairs, result.inside);
    zox_tst_check(result.pairs == borders, "[%i] borders of [%i], [%i] unready", result.pairs, borders, result.unready);
    zox_tst_check(!result.missing && !result.extra, "[%i] border faces missing, [%i] hidden", result.missing, result.extra);
    zox_tst_check(result.inside && !result.inside_missing && !result.inside_extra, "[%i] of [%i] faces inside missing, [%i] not owed",
        result.inside_missing, result.inside, result.inside_extra);
}
