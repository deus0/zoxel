typedef struct {
    byte* grid;
    int3 size;
    byte mark;
} WfcShapeRaster;

static void wfc_raster_cell(int3 position, void* data) {
    WfcShapeRaster* raster = data;
    raster->grid[int3_array_index2(position, raster->size)] |= raster->mark;
}

static byte* model_wfc_raster_mask(ecs* world, const entity shapes[4], int3 size) {
    const byte inside[] = { wfc_prefer_solid, 0, wfc_blocked, wfc_required };
    const byte outside[] = { wfc_prefer_air, wfc_blocked, 0, 0 };
    const int cells = int3_array_size(size);
    byte* mask = NULL;
    for (int i = 0; i < 4 && cells > 0; i++) {
        const entity shape = shapes[i];
        if (!shape || !zox_has(shape, Shape3)) {
            continue;
        }
        if (!mask) {
            mask = calloc(cells, 1);
        }
        byte* sampled = calloc(cells, 1);
        WfcShapeRaster raster = { sampled, size, 1 };
        const float authoring = 16; // the realm library's reference grid
        const Shape3Transform fit = { { size.x / authoring, size.y / authoring, size.z / authoring }, float3_zero };
        shape3_visit_occupied(world, shape, fit, size, wfc_raster_cell, &raster);
        for (int c = 0; c < cells; c++) {
            mask[c] |= sampled[c] ? inside[i] : outside[i];
        }
        free(sampled);
    }
    return mask;
}


static byte* model_wfc_shape_mask(const StackRun* run, int3 size) {
    ecs* world = run->world;
    const entity shapes[] = { stack_input_link(run, zox_id(PinShape)), stack_input_link(run, zox_id(PinWfcContain)),
        stack_input_link(run, zox_id(PinCutout)), stack_input_link(run, zox_id(PinWfcFill)) };
    return model_wfc_raster_mask(world, shapes, size);
}
