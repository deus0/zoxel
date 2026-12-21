// Frames read without waiting (the gif recorder, graphics/fun/gif.c): each copied into a buffer of its own as it's
//  drawn, taken once the gpu's past it (zox_gpu_fence_done), oldest first, a few frames late; the game doesn't stall
//  for them (a read that waits held a flyby to ~18fps, its streaming 3x the time a frame: what flickered hid)
#define vk_screen_reads_max 8

typedef struct {
    VkBuffer buffer;
    VkDeviceMemory memory;
    VkDeviceSize capacity;
    ulong serial;
    uint width, height;
    VkFormat format;
    int2 size;
    double time;
} vk_screen_read;

vk_screen_read vk_screen_reads[vk_screen_reads_max];
uint vk_screen_reads_first = 0, vk_screen_reads_count = 0;

// the frame drawn so far read later (zox_gpu_read_screen_end), time its tag; 0 if it couldn't (every buffer waiting)
static inline byte zox_gpu_read_screen_begin(int2 size, double time) {
    if (size.x <= 0 || size.y <= 0 || vk_screen_reads_count >= vk_screen_reads_max || !vulkan_frame_begin() ||
        !vk_readable)
    {
        return 0;
    }
    vulkan_target_frame_if_texture();
    vk_screen_read* read = &vk_screen_reads[(vk_screen_reads_first + vk_screen_reads_count) % vk_screen_reads_max];
    const VkDeviceSize bytes = (VkDeviceSize) vk_extent.width * vk_extent.height * vulkan_screen_pixel_bytes(vk_color_format);
    if (read->capacity < bytes) {
        if (read->buffer) {
            vkDestroyBuffer(vk_device, read->buffer, NULL);
            vkFreeMemory(vk_device, read->memory, NULL);
        }
        read->capacity = 0;
        if (!vulkan_create_host_buffer(bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &read->buffer, &read->memory)) {
            read->buffer = VK_NULL_HANDLE;
            return 0;
        }
        read->capacity = bytes;
    }
    read->width = vk_extent.width;
    read->height = vk_extent.height;
    read->format = vk_color_format;
    read->size = size;
    read->time = time;
    vulkan_screen_copy(read->buffer);
    read->serial = vk_serial_recording();
    vulkan_submit(0);
    vk_screen_reads_count++;
    return 1;
}

// the oldest read begun, its rgb (free it), size and time; NULL if none, or the gpu's not past it and not wait
static inline byte* zox_gpu_read_screen_end(int2* size, double* time, byte wait) {
    if (!vk_screen_reads_count) {
        return NULL;
    }
    vk_screen_read* read = &vk_screen_reads[vk_screen_reads_first];
    if (!zox_gpu_fence_done(read->serial)) {
        if (!wait) {
            return NULL;
        }
        vkQueueWaitIdle(vk_queue);
        vk_serial_done = vk_serial_submitted;
    }
    vk_screen_reads_first = (vk_screen_reads_first + 1) % vk_screen_reads_max;
    vk_screen_reads_count--;
    *size = read->size;
    *time = read->time;
    byte* rgb = malloc((size_t) read->size.x * read->size.y * 3);
    const byte* rgba = NULL;
    vkMapMemory(vk_device, read->memory, 0, VK_WHOLE_SIZE, 0, (void**) &rgba);
    if (rgb && rgba) {
        vulkan_screen_rgb(rgba, read->width, read->height, read->format, read->size, rgb);
    }
    vkUnmapMemory(vk_device, read->memory);
    return rgb;
}

void vulkan_dispose_screen_reads() {
    for (uint i = 0; i < vk_screen_reads_max; i++) {
        vk_screen_read* read = &vk_screen_reads[i];
        if (read->buffer) {
            vkDestroyBuffer(vk_device, read->buffer, NULL);
            vkFreeMemory(vk_device, read->memory, NULL);
        }
        *read = (vk_screen_read) { 0 };
    }
    vk_screen_reads_first = vk_screen_reads_count = 0;
}
