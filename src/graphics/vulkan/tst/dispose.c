// vulkan_dispose_program: a program disposed while a frame records is kept till that frame is done, then destroyed
//  - destroyed at once, a pipeline the recording frame had bound invalidated its command buffer: leaving a game (its
//    realm's materials disposed) crashed the Quest and the desktop (2026-12-21, tst end_game_cleanup on vulkan)
//  - a program of its own from the first shader pair that links, disposed mid frame: still there, then gone
int zox_tst_vulkan_dispose_stage = 0;
uint zox_tst_vulkan_dispose_id = 0;
ulong zox_tst_vulkan_dispose_presented = 0;
byte zox_tst_vulkan_dispose_kept = 0;      // still there after its dispose, the frame recording
byte zox_tst_vulkan_dispose_gone = 0;

static inline uint zox_tst_vulkan_dispose_spawn() {
    for (uint id = 1; id < vk_shaders.count; id++) {
        const vk_shader* vertex = vk_shader_of(id);
        const vk_shader* fragment = vk_shader_of(id + 1);
        if (vertex && fragment && !vertex->fragment && fragment->fragment) {
            const uint program = spawn_gpu_material_program((guint2) { id, id + 1 });
            if (program) {
                return program;
            }
        }
    }
    return 0;
}

byte zox_tst_vulkan_dispose_ready(ecs* world) {
    (void) world;
    if (vk_frames_presented < 3) {
        return 0;
    }
    if (zox_tst_vulkan_dispose_stage == 0) {
        // tests run after the frame's submit: the next frame's recording begun now, as a draw begins it
        if (!vulkan_frame_begin()) {
            return 0;
        }
        zox_tst_vulkan_dispose_id = zox_tst_vulkan_dispose_spawn();
        if (!zox_tst_vulkan_dispose_id) {
            return 1;
        }
        zox_gpu_dispose_program(zox_tst_vulkan_dispose_id);
        zox_tst_vulkan_dispose_kept = vk_program_of(zox_tst_vulkan_dispose_id) != NULL;
        zox_tst_vulkan_dispose_presented = vk_frames_presented;
        zox_tst_vulkan_dispose_stage = 1;
        return 0;
    }
    // frames in flight done
    if (vk_frames_presented < zox_tst_vulkan_dispose_presented + 4) {
        return 0;
    }
    zox_tst_vulkan_dispose_gone = vk_program_of(zox_tst_vulkan_dispose_id) == NULL;
    return 1;
}

void zox_tst_vulkan_dispose_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vulkan_dispose_id, "no shader pair linked into a program");
    zox_tst_check(zox_tst_vulkan_dispose_kept, "a program disposed mid frame was destroyed at once (its pipelines "
        "bound in the recording frame, its command buffer invalid)");
    zox_tst_check(zox_tst_vulkan_dispose_gone, "a program disposed mid frame was never destroyed");
}
