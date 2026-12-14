// The XR simulator's multiview target (xr/sim, doc/plans/multiview.md): a 2 layer image of the frame's format, drawn
//  as an external views target (fun/external.c), each layer then copied to its half of the window
typedef struct {
    VkImage image;
    VkDeviceMemory memory;
    uint target;
    int2 size;
} vk_views_image;

vk_views_image vk_sim_views;

// a layer's barrier, from one layout to another
static inline void vulkan_layer_barrier(VkCommandBuffer commands, VkImage image, uint layers, VkImageLayout from,
    VkImageLayout to, VkAccessFlags src, VkAccessFlags dst)
{
    const VkImageMemoryBarrier barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = src,
        .dstAccessMask = dst,
        .oldLayout = from,
        .newLayout = to,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = image,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, layers },
    };
    vkCmdPipelineBarrier(commands, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
        0, 0, NULL, 0, NULL, 1, &barrier);
}

// the simulator's target for size (made again for another), its external target id, 0 if it couldn't be made
//  - its old one's image kept (its target can't go alone): a resized window leaks one, the simulator is a dev tool
uint vulkan_sim_views(int2 size) {
    if (vk_sim_views.target && int2_equals(vk_sim_views.size, size)) {
        return vk_sim_views.target;
    }
    vk_sim_views = (vk_views_image) { .size = size };
    if (!vulkan_create_image_array((VkExtent2D) { size.x, size.y }, vk_color_format,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, 1, 2, &vk_sim_views.image,
        &vk_sim_views.memory))
    {
        return 0;
    }
    vulkan_layer_barrier(vulkan_upload_commands(), vk_sim_views.image, 2, VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
    vk_sim_views.target = vulkan_external_target(vk_sim_views.image, vk_color_format, size, 1);
    return vk_sim_views.target;
}

// the simulator's layer copied into the frame's image at position (gl's, from the bottom left)
void vulkan_sim_views_copy(byte layer, int2 position) {
    if (!vk_sim_views.target || !vulkan_frame_begin()) {
        return;
    }
    vulkan_target_frame_if_texture();
    const VkCommandBuffer commands = vk_contexts[0].commands;
    const VkImage frame = vk_images[vk_image];
    const int2 size = vk_sim_views.size;
    vkCmdEndRenderPass(commands);
    vulkan_layer_barrier(commands, frame, 1, vk_final_layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    vulkan_layer_barrier(commands, vk_sim_views.image, 2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT);
    const int top = (int) vk_extent.height - position.y - size.y;
    const VkImageCopy copy = {
        .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, layer, 1 },
        .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
        .dstOffset = { position.x, int_max(0, top), 0 },
        .extent = { int_min(size.x, (int) vk_extent.width - position.x), int_min(size.y, (int) vk_extent.height), 1 },
    };
    vkCmdCopyImage(commands, vk_sim_views.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, frame,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    vulkan_layer_barrier(commands, vk_sim_views.image, 2, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
    vulkan_layer_barrier(commands, frame, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, vk_final_layout,
        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
    vulkan_target_frame(vk_pass_load);
}

void vulkan_dispose_sim_views() {
    if (vk_sim_views.image) {
        vkDestroyImage(vk_device, vk_sim_views.image, NULL);
        vkFreeMemory(vk_device, vk_sim_views.memory, NULL);
    }
    vk_sim_views = (vk_views_image) { 0 };
}
