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

// a 2 layer offscreen target (multiview, as gl's opengl/fun/multiview.c): colour (bytes or half floats, mips for
//  bloom), depth and outline mask, both layers drawn at once by the views texture pass (targets.c), read as arrays by
//  one multiview pass (xr's eyes' post processing, eye_pass.frag)
typedef struct {
    guint color;
    guint rbo;
    guint fbo;
    int2 size;
    byte hdr;
    byte mips;
} zox_gpu_views_offscreen;

void zox_gpu_views_offscreen_dispose(zox_gpu_views_offscreen* target) {
    if (target->fbo) {
        zox_gpu_dispose_fbo(target->fbo);
        zox_gpu_dispose_rbo(target->rbo);
        zox_gpu_dispose_texture(target->color);
    }
    *target = (zox_gpu_views_offscreen) { 0 };
}

// made (again for another size or format), not bound
void zox_gpu_views_offscreen_make(zox_gpu_views_offscreen* target, int2 size, byte hdr, byte mips) {
    if (target->fbo && (!int2_equals(target->size, size) || target->hdr != hdr || target->mips != mips)) {
        zox_gpu_views_offscreen_dispose(target);
    }
    if (target->fbo) {
        return;
    }
    *target = (zox_gpu_views_offscreen) { .size = size, .hdr = hdr, .mips = mips };
    target->color = spawn_gpu_texture_buffer();
    zox_gpu_set_texture_views(target->color, size, hdr, mips);
    target->rbo = zox_gpu_create_rbo();
    zox_gpu_set_rbo_views(target->rbo, size);
    target->fbo = zox_gpu_create_fbo();
    zox_gpu_link_fbo_rbo(target->fbo, target->rbo);
    zox_gpu_fbo_to_texture(target->fbo, target->color);
}

// made and bound: both layers drawn from here (its depth and mask cleared)
void zox_gpu_views_offscreen_bind(zox_gpu_views_offscreen* target, int2 size, byte hdr, byte mips) {
    zox_gpu_views_offscreen_make(target, size, hdr, mips);
    zox_gpu_bind_fbo(target->fbo);
}

// back to the frame: its mips made (bloom reads them; as a bound target's pass ends, else here)
void zox_gpu_views_offscreen_mips(zox_gpu_views_offscreen* target) {
    if (vk_fbo_bound == target->fbo) {
        zox_gpu_reset_fbo();
        return;
    }
    vk_texture* texture = vk_texture_of(target->color);
    if (!texture || !texture->image || texture->mips <= 1 || !vulkan_frame_begin()) {
        return;
    }
    vulkan_target_frame_if_texture();
    vkCmdEndRenderPass(vk_contexts[0].commands);
    vulkan_texture_mips(vk_contexts[0].commands, texture);
    vulkan_target_frame(vk_pass_load);
}

// its colour, depth and mask on texture units 0, 1 and 2, for the eyes' one post pass (eye_pass.frag), or unbound
void zox_gpu_views_offscreen_read(const zox_gpu_views_offscreen* target) {
    zox_gpu_bind_texture(target ? target->color : 0);
    zox_gpu_bind_texture_unit(1, target ? target->rbo : 0);
    zox_gpu_bind_texture_unit(2, target ? zox_gpu_rbo_mask(target->rbo) : 0);
}

// one image's layer copied into another's (aspect, the layouts each is left in between passes)
static inline void vulkan_views_copy_image(VkCommandBuffer commands, VkImage from, byte layer, VkImage to, byte to_layer,
    VkImageAspectFlags aspect, VkImageLayout layout, int2 size)
{
    vulkan_layers_barrier_at(commands, from, aspect, layer, 1, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    vulkan_layers_barrier_at(commands, to, aspect, to_layer, 1, layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageCopy copy = {
        .srcSubresource = { aspect, 0, layer, 1 },
        .dstSubresource = { aspect, 0, to_layer, 1 },
        .extent = { size.x, size.y, 1 },
    };
    vkCmdCopyImage(commands, from, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, to, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    vulkan_layers_barrier_at(commands, from, aspect, layer, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);
    vulkan_layers_barrier_at(commands, to, aspect, to_layer, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, layout);
}

// a layer of from copied into a layer of to, its colour, depth and mask (each eye drawn alone into from's both,
//  multiview's reference); from left unbound, the frame bound again
void zox_gpu_views_offscreen_copy_layer(const zox_gpu_views_offscreen* from, byte layer, const zox_gpu_views_offscreen* to, byte to_layer) {
    if (vk_fbo_bound == from->fbo) {
        zox_gpu_reset_fbo();
    }
    vk_texture* a = vk_texture_of(from->color);
    vk_texture* b = vk_texture_of(to->color);
    vk_rbo* c = vk_rbo_of(from->rbo);
    vk_rbo* d = vk_rbo_of(to->rbo);
    if (!a || !b || !c || !d || !a->image || !b->image || !c->image || !d->image || !vulkan_frame_begin()) {
        return;
    }
    vulkan_target_frame_if_texture();
    const VkCommandBuffer commands = vk_contexts[0].commands;
    vkCmdEndRenderPass(commands);
    vulkan_views_copy_image(commands, a->image, layer, b->image, to_layer, VK_IMAGE_ASPECT_COLOR_BIT,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, from->size);
    vulkan_views_copy_image(commands, c->image, layer, d->image, to_layer, VK_IMAGE_ASPECT_DEPTH_BIT,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, from->size);
    if (c->mask_image && d->mask_image) {
        vulkan_views_copy_image(commands, c->mask_image, layer, d->mask_image, to_layer, VK_IMAGE_ASPECT_COLOR_BIT,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, from->size);
    }
    a->used = b->used = c->used = d->used = vk_serial_recording();
    vulkan_target_frame(vk_pass_load);
}
