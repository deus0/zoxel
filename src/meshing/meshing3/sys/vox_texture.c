// a block's faces (and its item's picture), plain: a side of its model each (fun/model_bake.c; icons: pre/model_icon.c)
byte is_debug_sides = direction_none; // direction_none | direction_front
const color air_vox_color = { 15, 15, 25, 88 };

void generate_vox_debug_texture(
    color *data,
    const int2 size,
    byte side)
{
    color fill = air_vox_color;
    if (is_debug_sides == direction_up && side == direction_up) {
        fill = (color) { 255, 0, 0, 255 };
    } else if (is_debug_sides == direction_down && side == direction_down) {
        fill = (color) { 55, 0, 0, 255 };
    } else if (is_debug_sides == direction_back && side == direction_back) {
        fill = (color) { 0, 55, 0, 255 };
    } else if (is_debug_sides == direction_front && side == direction_front) {
        fill = (color) { 0, 255, 0, 255 };
    } else if (is_debug_sides == direction_left && side == direction_left) {
        fill = (color) { 0, 0, 255, 255 };
    } else if (is_debug_sides == direction_right && side == direction_right) {
        fill = (color) { 0, 0, 55, 255 };
    } else {
        return;
    }
    for (int i = 0; i < size.x * size.y; i++) {
        data[i] = fill;
    }
}

// a side of a model drawn plain: a voxel not on the side's own layer darker, as where there's none (air)
//  - materials (NULL: all solid): a see through voxel's colour over the solid one behind it at alpha
void generate_vox_texture(
    color* data,
    int2 size,
    const VoxelNode *chunk,
    const color_rgb *colors,
    byte side,
    byte depth,
    int2 toffset,
    int2 vox_texture_size,
    color air,
    const byte* materials,
    float alpha)
{
    if (!chunk) {
        return;
    }
    const int length = octree_size(depth);
    if (vox_texture_size.x > length || vox_texture_size.y > length) {
        zox_loge("[generate_vox_texture]: Edge OOB size: [%ix%i] depth: [%i] length: [%i]", vox_texture_size.x,
            vox_texture_size.y, depth, length);
        return;
    }
    const VoxSide v = { chunk, colors, materials, alpha, depth, side, vox_texture_size };
    byte* depths = calloc(size.x * size.y, 1);
    for (int y = 0; y < vox_texture_size.y; y++) {
        for (int x = 0; x < vox_texture_size.x; x++) {
            data[int2_array_index(int2_add((int2) { x, y }, toffset), size)] = air;
        }
    }
    draw_vox_side(data, depths, size, toffset, &v);
    // a texture bigger than its model has its last layer (its front, right and top) past the model's
    const byte past = size.x > length && (side == direction_front || side == direction_right || side == direction_up);
    for (int y = 0; y < vox_texture_size.y; y++) {
        for (int x = 0; x < vox_texture_size.x; x++) {
            const int index = int2_array_index(int2_add((int2) { x, y }, toffset), size);
            if (past || depths[index] != 1) {
                data[index] = color_multiply_float(data[index], 0.8f);
            }
        }
    }
    free(depths);
}

// TODO: Offset by chunk size difference to node size
void vox_texture_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    // color air_color = (color) { 255, 0, 0, 255 };
    color debug_color = (color) { 15, 155, 15, 255 };
    color air_color = (color) { 0, 0, 0, 0 };
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TextureSize);
    zox_sys_in(VoxBakeSide);
    zox_sys_out(TextureData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TextureSize, size);
        zox_sys_i(VoxBakeSide, side);
        entity vox = zox_get_link(world, e, ModelLink);
        zox_sys_o(TextureData, data);
        // NOTE: It had to be delayed one frame due to the Generating Vox Time
        if (!zox_valid(vox)) {
            zox_loge("Invalid Vox on Texture [%s]", zox_getn(e));
            continue;
        }
        if (!zox_has(vox, VoxelNode) ||
            !zox_has(vox, ColorRGBs) ||
            !zox_has(vox, ChunkSize) ||
            !zox_has(vox, NodeDepth))
        {
            zox_loge("Invalid Vox [%s] Components on Texture [%s]",
                zox_getn(vox),
                zox_getn(e));
            continue;
        }
        // NOTE: Delays the texture until its done: its graph still running (Generating, model_graph_run)
        if (zox_has(vox, Generating)) {
            if (dbg_log) {
                zox_log("Texture [%s] waiting on model to generate [%s]",
                    zox_get_name(e),
                    zox_get_name(vox));
            }
            continue;
        }
        // byte is_center = zox_has(e, CenterVoxTexture);
        const VoxelNode* voctree = zox_get(vox, VoxelNode);
        const ColorRGBs* colors = zox_get(vox, ColorRGBs);
        int3 vox_size = zox_getv(vox, ChunkSize);
        // max depth tho
        byte bake_depth = next_power_of_two_root(int_max(size->value.x, size->value.y));
        byte vox_depth = zox_getv(vox, NodeDepth);
        // NOTE: We reduce bake depth if its greater than our models depth; a small model fits at its own
        if (bake_depth > vox_depth ||
            int_max(vox_size.x, int_max(vox_size.y, vox_size.z)) <= int_min(size->value.x, size->value.y)) {
            bake_depth = vox_depth;
        }
        // we should offset texture and use a grab vox bounds
        int2 vox_texture_size = int2_zero;
        if (side->value == direction_front || side->value == direction_back) {
            vox_texture_size = (int2) { vox_size.x, vox_size.y };
        } else if (side->value == direction_left || side->value == direction_right) {
            vox_texture_size = (int2) { vox_size.y, vox_size.z };
        } else if (side->value == direction_down || side->value == direction_up) {
            vox_texture_size = (int2) { vox_size.x, vox_size.z };
        }
        // NOTE: Reduces by division when bake depth is less than model depth
        // TODO: Base this on depth difference instead
        for (byte j = bake_depth; j < vox_depth; j++) {
            vox_texture_size.x /= 2;
            vox_texture_size.y /= 2;
        }
        if (vox_texture_size.x > size->value.x ||
            vox_texture_size.y >  size->value.y)
        {
            zox_loge("Vox Texture e[%s] v[%s] Size (still) too large [%ix%i] > [%ix%i]",
                zox_get_name(e),
                zox_get_name(vox),
                vox_texture_size.x,
                vox_texture_size.y,
                size->value.x,
                size->value.y);
            continue;
        }
        int2 texture_offset = int2_sub(size->value, vox_texture_size);
        texture_offset = int2_divide1(texture_offset, 2);
        int new_size = size->value.x * size->value.y;
        if (dbg_log >= 2) {
            zox_log("Vox Texture Debug e[%s] v[%s] offset %ix%i - vox_texture_size [%ix%i] - texture_size %ix%i - vox_size %ix%ix%i - pixels length [%i]",
                zox_get_name(e),
                zox_get_name(vox),
                texture_offset.x,
                texture_offset.y,
                vox_texture_size.x,
                vox_texture_size.y,
                size->value.x,
                size->value.y,
                vox_size.x,
                vox_size.y,
                vox_size.z,
                new_size);
        }
        if (new_size <= 0) {
            for (int j = 0; j < data->length; j++) {
                data->value[j] = debug_color;
            }
            zox_loge("No Size on Texture!!!");
            continue;
        }
        resize_TextureData(data, new_size);
        if (!data->value) {
            zox_loge("Failure resizing texture [%s]:[%ix%i]",
                zox_get_name(e),
                size->value.x,
                size->value.y);
            continue;
        }
        if (texture_offset.x || texture_offset.y) {
            // clear all to air first
            for (int j = 0; j < data->length; j++) {
                data->value[j] = air_color;
            }
        }
        // Testing
        // the vox's octree locked while read, writers can run alongside (thread_safety.md)
        byte materials[256];
        const byte see_through = vox_material_table(zox_has(vox, MaterialIDs) ? zox_get(vox, MaterialIDs) : NULL, materials);
        spinlock* vlock = zox_octree_lock(world, vox);
        zox_octree_read_begin(vlock);
        generate_vox_texture(
            data->value,
            size->value,
            voctree,
            colors->value,
            side->value,
            bake_depth,
            texture_offset,
            vox_texture_size,
            air_color,
            see_through ? materials : NULL,
            see_through ? vox_see_through_alpha(world, vox) : 0);
        zox_octree_read_end(vlock);
        if (is_debug_sides != direction_none) {
            generate_vox_debug_texture(
                data->value,
                size->value,
                side->value);
        }
        if (texture_offset.x || texture_offset.y) {
            add_texture_outline(data->value, size->value, air_color, color_black);
        }
        if (texture_mode == zox_texture_mode_flat) {
            texture_flatten(data->value, data->length);
        }
        generate_end(world, e, zox_id(GenerateVoxTexture));
        zox_add(e, TextureDirty);
        if (dbg_log) {
            zox_log("Generated Vox Texture [%s]: Model [%s] Offset [%ix%i] vox_texture_size [%ix%i] texture_size [%ix%i] vox_size [%ix%ix%i] pixels length [%i]",
                zox_get_name(e),
                zox_get_name(vox),
                texture_offset.x,
                texture_offset.y,
                vox_texture_size.x,
                vox_texture_size.y,
                size->value.x,
                size->value.y,
                vox_size.x,
                vox_size.y,
                vox_size.z,
                new_size);
            zox_log("   - Bake Depth [%i] Side [%i] Vox Depth [%i] Generating [%i]",
                bake_depth,
                side->value,
                vox_depth,
                zox_has(vox, Generating));
        }
    }
    zox_sys_on_end();
} zoxd_system(vox_texture_system);
