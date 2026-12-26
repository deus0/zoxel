// tst: combine_many_parts, a body of more parts than a byte counts is combined, its last part's voxels in it (it looped for good)
//  - run: bash bsh/tst.sh combine_many_parts
#define zox_tst_combine_many 300

static void zox_tst_combine_many_parts_check(ecs* world) {
    const entity none = zox_tst_combine_colors_vox(world, 1, 0, 0);
    const entity last = zox_tst_combine_colors_vox(world, 8, 0, 1);
    const entity e = zox_tst_combine_colors_body(world, none, none);
    CombineList* voxes = zox_getm(e, CombineList);
    CombinePositions* positions = zox_getm(e, CombinePositions);
    resize_CombineList(voxes, zox_tst_combine_many);
    resize_CombinePositions(positions, zox_tst_combine_many);
    for (int i = 0; i < zox_tst_combine_many; i++) {
        const byte is_last = i == zox_tst_combine_many - 1;
        voxes->value[i] = is_last ? last : none;
        positions->value[i] = (byte3) { is_last * combine_colors_length, 0, 0 };
    }
    zox_add(e, CombineVox);
    zox_run(world, zox_id(combine_vox_system));
    int most = 0;
    const int gone = zox_tst_combine_colors_gone(world, e, last, combine_colors_length, &most);
    zox_tst_check(!gone && !most, "of its last part [%i] voxels are gone, its colours [%i] off", gone, most);
    zox_delete(e);
    zox_delete(last);
    zox_delete(none);
}
