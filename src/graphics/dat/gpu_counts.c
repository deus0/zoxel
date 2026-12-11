// live gpu object counts, for leak checks (the tests' "still waiting" line logs them, graphics/tst)
int zox_gpu_buffers_live = 0;
int zox_gpu_textures_live = 0;
int zox_gpu_buffers_freed = 0;
int zox_gpu_shaders_live = 0;
int zox_gpu_programs_live = 0;
int zox_gpu_fbos_live = 0;
int zox_gpu_rbos_live = 0;
