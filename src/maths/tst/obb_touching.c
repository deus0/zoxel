// manual test: maths_obb_touching, a box's surface and where two touch (bounds/obb.c)
//  - a point over a box's top, one off its corner and one in it: the nearest place on it, the way out, how far
//  - a way out of a turned box's middle comes out on the face it's to
//  - a small box a little into a big one's top touches by its 4 corners, each as deep; hanging half off its edge, by a face
//    cut at the edge; turned 45 degrees over a box its own size, by the 8 corners of what they share
//  - a line at a turned box's face goes in where it's met, out of that face; past it, short of it or from in it, not at all
//  - run: bash bsh/tst.sh maths_obb_touching
static void zox_tst_maths_obb_surface(void) {
    const obb box = obb_aligned((float3) { 1, 0, 0 }, (float3) { 1, 0.5f, 2 });
    float3 surface, normal;
    float off = obb_surface(&box, (float3) { 1.5f, 0.8f, 1 }, &surface, &normal);
    zox_tst_check(fabsf(off - 0.3f) < 1e-5f && float3_distance(surface, (float3) { 1.5f, 0.5f, 1 }) < 1e-5f && normal.y > 0.999f,
        "over its top it's [%f] off, at [%f %f %f]", off, surface.x, surface.y, surface.z);
    off = obb_surface(&box, (float3) { 2.3f, 0.9f, 0 }, &surface, &normal);
    zox_tst_check(fabsf(off - 0.5f) < 1e-5f && float3_distance(surface, (float3) { 2, 0.5f, 0 }) < 1e-5f, "off its edge it's [%f] off", off);
    off = obb_surface(&box, (float3) { 1.2f, -0.4f, 0 }, &surface, &normal);
    zox_tst_check(fabsf(off + 0.1f) < 1e-5f && normal.y < -0.999f, "in it it's [%f] off, its way out [%f] up", off, normal.y);
    const obb turned = obb_new(float3_zero, quaternion_from_axis_angle(float3_up, (float) M_PI / 6), (float3) { 1, 1, 1 });
    const float3 out = obb_way_out(&turned, (float3) { 1, 0, 0 }, &normal);
    zox_tst_check(fabsf(out.x - 1 / cosf((float) M_PI / 6)) < 1e-4f && fabsf(normal.x - cosf((float) M_PI / 6)) < 1e-4f,
        "a turned box's way out along x is at [%f]", out.x);
}

static void zox_tst_maths_obb_ray(void) {
    const obb box = obb_new((float3) { 0, 0, 3 }, quaternion_from_axis_angle(float3_up, (float) M_PI / 6), (float3) { 1, 1, 1 });
    float along;
    float3 normal;
    // its near face is 1 off its middle along its own z: met on x 0 at 1 / cos 30 nearer
    const byte met = obb_ray(&box, float3_zero, (float3) { 0, 0, 4 }, &along, &normal);
    zox_tst_check(met && fabsf(along * 4 - (3 - 1 / cosf((float) M_PI / 6))) < 1e-4f && fabsf(normal.z + cosf((float) M_PI / 6)) < 1e-4f,
        "a line at a turned box met it [%i] at [%f], its way out [%f %f %f]", met, along * 4, normal.x, normal.y, normal.z);
    zox_tst_check(!obb_ray(&box, float3_zero, (float3) { 0, 0, 1 }, &along, &normal), "a line short of a box met it");
    zox_tst_check(!obb_ray(&box, (float3) { 0, 2, 0 }, (float3) { 0, 2, 6 }, &along, &normal), "a line over a box met it");
    zox_tst_check(!obb_ray(&box, box.centre, (float3) { 0, 0, 6 }, &along, &normal), "a line from in a box met it");
}

static void zox_tst_maths_obb_touching_check(ecs* world) {
    (void) world;
    zox_tst_maths_obb_surface();
    zox_tst_maths_obb_ray();
    const obb big = obb_aligned(float3_zero, (float3) { 2, 1, 2 });
    const struct { obb box; int count; float most_x; } cases[3] = {
        { obb_aligned((float3) { 0.5f, 1.4f, 0 }, float3_single(0.5f)), 4, 1 },
        { obb_aligned((float3) { 2, 1.4f, 0 }, float3_single(0.5f)), 4, 2 },
        { obb_new((float3) { 0, 1.9f, 0 }, quaternion_from_axis_angle(float3_up, (float) M_PI / 4), (float3) { 2, 1, 2 }), 8, 2 } };
    for (int i = 0; i < 3; i++) {
        float3 normal, points[8];
        float depth, depths[8];
        zox_tst_check(obb_contact(&cases[i].box, &big, &normal, &depth), "box [%i] doesn't touch", i);
        const int count = obb_touching(&cases[i].box, &big, normal, 0.01f, points, depths);
        zox_tst_check(count == cases[i].count, "box [%i] touches by [%i] points, not [%i]", i, count, cases[i].count);
        float most_x = -9;
        for (int k = 0; k < count; k++) {
            most_x = fmaxf(most_x, points[k].x);
            zox_tst_check(fabsf(depths[k] - 0.1f) < 1e-4f, "box [%i]'s point [%i] is [%f] deep, not 0.1", i, k, depths[k]);
        }
        zox_tst_check(fabsf(most_x - cases[i].most_x) < 1e-4f, "box [%i] touches as far as [%f], not [%f]", i, most_x, cases[i].most_x);
    }
}

static void zox_tsts_obb_touching(void) {
    zox_tst_add("maths_obb_touching", zox_tst_maths_ready, zox_tst_maths_obb_touching_check, 10);
    zox_tst_set_manual("maths_obb_touching");
    zox_tst_set_setup("maths_obb_touching", NULL, 1);
}
