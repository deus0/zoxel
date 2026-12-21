// a file a backend keeps its compiled pipelines in between runs (vulkan's pipeline cache: fun/draw.c), set by the saves
//  module once it knows its folder (settings' load); empty: kept for the run only
char zox_gpu_cache_file[1024] = "";
