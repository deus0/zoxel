// Drawing into images another api owns (OpenXR's eye swapchains, xr/openxr/vulkan.c), as the frame's image is drawn
//  - an external target: the image (in VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL before and after, as OpenXR hands
//    its images over), a depth image of its own, a framebuffer; its pass is the frame pass's formats (R8G8B8A8
//    unorm, the offscreen frame's), so the frame's pipelines draw into it
//  - drawn as the frame is (vk_target_texture 0: y flipped by the viewport into gl's y up), so its rows are vulkan's,
//    top first, as OpenXR's vulkan images are read
//  - a split (workers.c) carries on in vk_pass_external_load: the frame's carry on pass would leave the image in
//    the frame's final layout, not the one OpenXR takes back
//  - vulkan_external_submit after drawing one: its commands queued before the other api lets go of the image
//    (xrReleaseSwapchainImage), the frame carries on after (vk_pass_load)
//  - views (multiview, doc/plans/multiview.md): a 2 layer image, both layers drawn by one pass (vk_pass_views, its
//    view mask both, its pipelines its own: vk_pipeline_key's views), or a layer alone (zox_gpu_views_layer: an
//    eye's post processing and lids, by the frame's pipelines in vk_pass_external_load)
#define vk_external_targets_max 32

typedef struct {
    VkImageView view;
    VkImage depth;
    VkDeviceMemory depth_memory;
    VkImageView depth_view;
    VkFramebuffer framebuffer;
    VkExtent2D extent;
    byte views;                     // 2 layers, its framebuffer vk_pass_views'
    VkImageView layer_views[4];     // views: each layer's colour, then each layer's depth
    VkFramebuffer layers[2];        // views: each layer's alone, vk_pass_external_load's
} vk_external_target;

vk_external_target vk_external_targets[vk_external_targets_max];
uint vk_external_targets_count = 0;
uint vk_external_bound = 0;         // the target drawn now

// an external target's pass: begin clears its depth, else it carries on; views draws both layers at once
static inline VkRenderPass vulkan_create_external_pass(VkFormat format, byte begin, byte views) {
    const VkAttachmentDescription attachments[2] = {
        {
            .format = format,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,       // the eyes clear their own rect
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        },
        {
            .format = vk_depth_format,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = begin ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = begin ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        },
    };
    const VkAttachmentReference color = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    const VkAttachmentReference depth = { 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    const VkSubpassDescription subpass = {
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount = 1,
        .pColorAttachments = &color,
        .pDepthStencilAttachment = &depth,
    };
    const VkSubpassDependency dependency = {
        .srcSubpass = VK_SUBPASS_EXTERNAL,
        .dstSubpass = 0,
        .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT
            | VK_PIPELINE_STAGE_TRANSFER_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT
            | VK_ACCESS_TRANSFER_READ_BIT,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
            | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
    };
    const uint mask = 3;    // both views, drawn together
    const VkRenderPassMultiviewCreateInfo multiview = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_MULTIVIEW_CREATE_INFO,
        .subpassCount = 1,
        .pViewMasks = &mask,
        .correlationMaskCount = 1,
        .pCorrelationMasks = &mask,
    };
    const VkRenderPassCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .pNext = views ? &multiview : NULL,
        .attachmentCount = 2,
        .pAttachments = attachments,
        .subpassCount = 1,
        .pSubpasses = &subpass,
        .dependencyCount = 1,
        .pDependencies = &dependency,
    };
    VkRenderPass pass = VK_NULL_HANDLE;
    vulkan_check(vkCreateRenderPass(vk_device, &info, NULL, &pass), "vkCreateRenderPass (external)");
    return pass;
}

// the passes, made at the first target (their format the targets')
static inline byte vulkan_external_passes(VkFormat format) {
    if (!vk_depth_format) {
        vk_depth_format = vulkan_pick_depth_format();
    }
    if (!vk_pass_external) {
        vk_pass_external = vulkan_create_external_pass(format, 1, 0);
        vk_pass_external_load = vulkan_create_external_pass(format, 0, 0);
    }
    if (zox_gpu_multiview && !vk_pass_views) {
        vk_pass_views = vulkan_create_external_pass(format, 1, 1);
        vk_pass_views_load = vulkan_create_external_pass(format, 0, 1);
    }
    return vk_pass_external && vk_pass_external_load && (!zox_gpu_multiview || (vk_pass_views && vk_pass_views_load));
}

static inline VkFramebuffer vulkan_external_framebuffer(VkRenderPass pass, VkImageView color, VkImageView depth,
    VkExtent2D extent)
{
    const VkImageView attachments[2] = { color, depth };
    const VkFramebufferCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
        .renderPass = pass,
        .attachmentCount = 2,
        .pAttachments = attachments,
        .width = extent.width,
        .height = extent.height,
        .layers = 1,
    };
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    vulkan_check(vkCreateFramebuffer(vk_device, &info, NULL, &framebuffer), "vkCreateFramebuffer (external)");
    return framebuffer;
}

// views: each layer's own views and framebuffer
static inline byte vulkan_external_layers(vk_external_target* target, VkImage image, VkFormat format) {
    for (byte i = 0; i < 2; i++) {
        target->layer_views[i] = vulkan_create_view_layers(image, format, VK_IMAGE_ASPECT_COLOR_BIT, i, 1);
        target->layer_views[2 + i] = vulkan_create_view_layers(target->depth, vk_depth_format, VK_IMAGE_ASPECT_DEPTH_BIT, i, 1);
        target->layers[i] = vulkan_external_framebuffer(vk_pass_external_load, target->layer_views[i],
            target->layer_views[2 + i], target->extent);
        if (!target->layers[i]) {
            return 0;
        }
    }
    return 1;
}

// a target drawing into image (format, size; views: its 2 layers, multiview), its id (1 up), 0 if it couldn't be made
uint vulkan_external_target(VkImage image, VkFormat format, int2 size, byte views) {
    if (vk_external_targets_count >= vk_external_targets_max || !vk_device || !vulkan_external_passes(format)) {
        return 0;
    }
    vk_external_target* target = &vk_external_targets[vk_external_targets_count];
    *target = (vk_external_target) { .extent = { size.x, size.y }, .views = views };
    const uint layers = views ? 2 : 1;
    if (!vulkan_create_image_array(target->extent, vk_depth_format, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 1,
        layers, &target->depth, &target->depth_memory))
    {
        return 0;
    }
    target->view = vulkan_create_view_layers(image, format, VK_IMAGE_ASPECT_COLOR_BIT, 0, layers);
    target->depth_view = vulkan_create_view_layers(target->depth, vk_depth_format, VK_IMAGE_ASPECT_DEPTH_BIT, 0, layers);
    target->framebuffer = vulkan_external_framebuffer(views ? vk_pass_views : vk_pass_external, target->view,
        target->depth_view, target->extent);
    if (!target->framebuffer || (views && !vulkan_external_layers(target, image, format))) {
        return 0;
    }
    return ++vk_external_targets_count;
}

// draws go into the bound target from here: its framebuffer and pass (views: both layers, or layer alone)
static inline void vulkan_external_pass(VkFramebuffer framebuffer, VkRenderPass pass, byte views) {
    vk_target_views = views;
    vk_target_framebuffer = framebuffer;
    vulkan_pass_begin(vk_contexts[0].commands, pass, VK_SUBPASS_CONTENTS_INLINE);
    vk_contexts[0].pipeline_bound = VK_NULL_HANDLE;
    vk_contexts[0].dynamic_dirty = 1;
}

// draws go into the external target until vulkan_external_submit
void vulkan_bind_external_target(uint id) {
    if (!id || id > vk_external_targets_count || !vulkan_frame_begin()) {
        return;
    }
    const vk_external_target* target = &vk_external_targets[id - 1];
    vkCmdEndRenderPass(vk_contexts[0].commands);
    vk_fbo_bound = 0;
    vk_target_texture = 0;
    vk_target_external = 1;
    vk_external_bound = id;
    vk_target_extent = target->extent;
    vulkan_external_pass(target->framebuffer, target->views ? vk_pass_views : vk_pass_external, target->views);
}

// a views target bound at a layer alone, what's in it kept: a headset's eyes each drawn alone into the one image
//  (src/xr/openxr/vulkan.c)
void vulkan_bind_external_layer(uint id, byte layer) {
    if (!id || id > vk_external_targets_count || layer > 1 || !vulkan_frame_begin()) {
        return;
    }
    const vk_external_target* target = &vk_external_targets[id - 1];
    if (!target->views) {
        return;
    }
    vkCmdEndRenderPass(vk_contexts[0].commands);
    vk_fbo_bound = 0;
    vk_target_texture = 0;
    vk_target_external = 1;
    vk_external_bound = id;
    vk_target_extent = target->extent;
    vulkan_external_pass(target->layers[layer], vk_pass_external_load, 0);
}

// a views target's layer alone (an eye's overlays), or both again (layer 2): its pass carried on
void zox_gpu_views_layer(byte layer) {
    const vk_external_target* target = vk_external_bound ? &vk_external_targets[vk_external_bound - 1] : NULL;
    if (!target || !target->views || !vk_recording || !vk_target_external) {
        return;
    }
    vkCmdEndRenderPass(vk_contexts[0].commands);
    if (layer < 2) {
        vulkan_external_pass(target->layers[layer], vk_pass_external_load, 0);
    } else {
        vulkan_external_pass(target->framebuffer, vk_pass_views_load, 1);
    }
}

// what's drawn so far submitted (the external target's pass ended): it may be let go of now; draws after begin the
//  frame again on its own image (vk_pass_load)
void vulkan_external_submit() {
    if (!vk_recording) {
        return;
    }
    vkCmdEndRenderPass(vk_contexts[0].commands);
    vulkan_submit(0);
    vk_target_external = 0;
    vk_target_views = 0;
    vk_external_bound = 0;
}

static inline void vulkan_destroy_pass(VkRenderPass* pass) {
    if (*pass) {
        vkDestroyRenderPass(vk_device, *pass, NULL);
        *pass = VK_NULL_HANDLE;
    }
}

void vulkan_dispose_external_targets() {
    for (uint i = 0; i < vk_external_targets_count; i++) {
        vk_external_target* target = &vk_external_targets[i];
        vkDestroyFramebuffer(vk_device, target->framebuffer, NULL);
        vkDestroyImageView(vk_device, target->view, NULL);
        vkDestroyImageView(vk_device, target->depth_view, NULL);
        for (byte j = 0; j < 4 && target->views; j++) {
            vkDestroyImageView(vk_device, target->layer_views[j], NULL);
        }
        for (byte j = 0; j < 2 && target->views; j++) {
            vkDestroyFramebuffer(vk_device, target->layers[j], NULL);
        }
        vkDestroyImage(vk_device, target->depth, NULL);
        vkFreeMemory(vk_device, target->depth_memory, NULL);
    }
    vk_external_targets_count = 0;
    vk_external_bound = 0;
    vulkan_destroy_pass(&vk_pass_external);
    vulkan_destroy_pass(&vk_pass_external_load);
    vulkan_destroy_pass(&vk_pass_views);
    vulkan_destroy_pass(&vk_pass_views_load);
}
