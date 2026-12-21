// the gpu's time on a frame: a timestamp as each of its command buffers begins and ends, read back once its frame's
//  fences are waited (vulkan_frame_begin, a frame in flight later), its submits summed (zox_gpu_frame_waited); the
//  profiler's report shows it beside the cpu's: a gpu bound frame (a Quest's) is slower than its systems say
//  - none where the queue can't time (timestampValidBits 0) or no pool
static VkQueryPool vk_timestamps = VK_NULL_HANDLE;
static float vk_timestamp_ns = 0;      // a tick's nanoseconds
static byte vk_timestamps_written[vk_frames_max * vk_submits_max];

static inline void vulkan_create_timestamps() {
    uint count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(vk_physical, &count, NULL);
    VkQueueFamilyProperties families[16];
    count = count < 16 ? count : 16;
    vkGetPhysicalDeviceQueueFamilyProperties(vk_physical, &count, families);
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(vk_physical, &properties);
    if (vk_queue_family >= count || !families[vk_queue_family].timestampValidBits || properties.limits.timestampPeriod <= 0) {
        return;
    }
    const VkQueryPoolCreateInfo pool = {
        .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
        .queryType = VK_QUERY_TYPE_TIMESTAMP,
        .queryCount = 2 * vk_frames_max * vk_submits_max,
    };
    if (vkCreateQueryPool(vk_device, &pool, NULL, &vk_timestamps) != VK_SUCCESS) {
        vk_timestamps = VK_NULL_HANDLE;
        return;
    }
    vk_timestamp_ns = properties.limits.timestampPeriod;
}

static inline void vulkan_dispose_timestamps() {
    if (vk_timestamps) {
        vkDestroyQueryPool(vk_device, vk_timestamps, NULL);
        vk_timestamps = VK_NULL_HANDLE;
    }
}

// a frame in flight's last use, its fences waited: its submits' gpu time summed
static inline void vulkan_timestamps_read(uint frame, uint submits) {
    if (!vk_timestamps) {
        return;
    }
    double ms = 0;
    byte any = 0;
    for (uint i = 0; i < submits && i < vk_submits_max; i++) {
        const uint slot = frame * vk_submits_max + i;
        if (!vk_timestamps_written[slot]) {
            continue;
        }
        vk_timestamps_written[slot] = 0;
        uint64_t ticks[2];
        if (vkGetQueryPoolResults(vk_device, vk_timestamps, slot * 2, 2, sizeof(ticks), ticks, sizeof(uint64_t),
            VK_QUERY_RESULT_64_BIT) == VK_SUCCESS && ticks[1] >= ticks[0]) {
            ms += (double) (ticks[1] - ticks[0]) * vk_timestamp_ns / 1000000.0;
            any = 1;
        }
    }
    if (any) {
        zox_gpu_frame_timed(ms);
    }
}

// as a command buffer begins (outside a pass): its slot's pair reset, the first written
static inline void vulkan_timestamp_begin(VkCommandBuffer commands, uint slot) {
    if (vk_timestamps) {
        vkCmdResetQueryPool(commands, vk_timestamps, slot * 2, 2);
        vkCmdWriteTimestamp(commands, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, vk_timestamps, slot * 2);
    }
}

// as it ends: the second, once its work's all done
static inline void vulkan_timestamp_end(VkCommandBuffer commands, uint slot) {
    if (vk_timestamps) {
        vkCmdWriteTimestamp(commands, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, vk_timestamps, slot * 2 + 1);
        vk_timestamps_written[slot] = 1;
    }
}
