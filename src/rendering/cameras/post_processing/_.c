/*
 *  Post Processing: a render camera's view drawn on its canvas through one pass (res/shaders/render_texture_rgb.frag)
 *
 *      - effects: blur, vignette, under water tint, eyelids (a camera's values, com), outlines, the tonemap, bloom; the
 *        pass reads them from its render texture's camera as it draws (fun/pass.c)
 *      - its colour target: half floats while a tonemap is on (doc/plans/hdr.md), else bytes
 *      - settings PostProcessing, Camera Outlines, Tonemap, Bloom and HDR (--nopost, --outlines / --nooutlines,
 *        --tonemap <n>, --bloom / --nobloom, --hdr / --nohdr: the screen in hdr, vulkan, fun/output.c)
 *      - its material: rendering2/mat/render_texture.c; tests: ui/render_textures/tst (eyelids, hdr_target)
 *
 * */
#include "com/_.c"
#include "set/_.c"
#include "fun/_.c"
#include "eve/_.c"
#include "pre/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void process_launch_post_processing(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "post_processing"), argv)) {
            process_arguments_post_processing(world, argv, 3);
        }
    }
}

static void gpu_dispose_hdr_output_event(iter* it) {
    zox_sys_world();
    gpu_dispose_hdr_output(world);
}

static void gpu_restore_hdr_output_event(iter* it) {
    zox_sys_world();
    gpu_restore_hdr_output(world);
}

void import_post_processing(ecs* world) {
    zox_on_add(gpu_dispose_hdr_output_event, [none] apps.GpuDispose);
    zox_on_add(gpu_restore_hdr_output_event, [none] apps.GpuRestore);
    zox_module(post_processing);
    zox_components_post_processing(world);
    spawn_prefabs_post_processing(world);
    static const char* launch_args[] = { "--outlines", "--nooutlines", "--tonemap", "--bloom", "--nobloom", "--hdr", "--nohdr", "--hdr-canvas" };
    spawn_launch_args(world, zox_lookup(world, "post_processing"), launch_args, 8);
    zox_on_add(process_launch_post_processing, [none] args.ArgInvoke);
    // hdr output (fun/output.c): the frame into its canvas before the cameras, encoded after everything's drawn, run by
    //  the camera and app systems (graphics/dat/hdr_output.c)
    zox_hdr_output_begin = hdr_output_begin;
    zox_hdr_output_end = hdr_output_end;
#ifdef zox_tests
    zox_tsts_noise_setting(world);
#endif
}
