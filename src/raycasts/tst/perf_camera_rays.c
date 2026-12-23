// tst: perf_camera_rays, a camera's ray made (camera_ray_system: its frustum's corners from its matrices, then the ray)
//  - 256 cameras a frame; run: bash bsh/tst.sh perf_camera_rays --release
#define zox_tst_pcr_cameras 256
static byte zox_tst_perf_camera_rays_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_perf_camera_rays_check(ecs* world) {
    static entity cameras[zox_tst_pcr_cameras];
    for (int i = 0; i < zox_tst_pcr_cameras; i++) {
        const float3 position = { i, 2, 0 };
        cameras[i] = zox_tst_rays_camera(world, position, (float3) { i, 2, -10 });
    }
    zox_tst_bench bench = { 0 };
    for (int run = 0; run < 20; run++) {
        const double begin = get_time_ms();
        for (int loop = 0; loop < 20; loop++) {
            zox_run(world, zox_id(camera_ray_system));
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, 20 * zox_tst_pcr_cameras);
    }
    int wrong = 0;
    for (int i = 0; i < zox_tst_pcr_cameras; i++) {
        wrong += zox_getv(cameras[i], RaycastNormal).z > -0.999f;
        zox_delete(cameras[i]);
    }
    zox_tst_check(!wrong, "[%i] cameras' rays don't point ahead", wrong);
    zox_tst_bench_log(&bench, "camera_ray", "camera");
}
