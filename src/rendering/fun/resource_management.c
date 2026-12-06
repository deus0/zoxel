// Entities whose GPU resources must be restored: disposal released their links, or initialization was skipped while
// disposed. Other zero links stay zero; a dirty mesh does not imply its initialization was interrupted.
entity_array_d* disposed_meshes = NULL;
entity_array_d* disposed_uvs = NULL;
entity_array_d* disposed_colors = NULL;
entity_array_d* disposed_textures = NULL;
entity_array_d* disposed_shaders = NULL;
entity_array_d* disposed_materials = NULL;

static inline void zox_disposed_add(entity_array_d** list, entity e) {
    if (!*list) {
        *list = create_entity_array_d(initial_dynamic_array_size);
    }
    entity_array_d_add(*list, e);
}

// Each entity of a disposed list still alive with T: e and its T, the list is let go of after.
#define zox_disposed_begin(list, T, name)\
    if (list) {\
        for (size_t list_i = 0; list_i < list->size; list_i++) {\
            const entity e = list->data[list_i];\
            T* name = zox_valid(e) ? zox_get_mut(e, T) : NULL;\
            if (!name) continue

#define zox_disposed_end(list)\
        }\
        dispose_entity_array_d(list);\
        list = NULL;\
    }

// A material's cached uniform locations (T, made by create_T) looked up again: a restore relinked its program.
#define zox_gpu_relocate(T)\
    zox_each_begin(T);\
        const MaterialGPULink* material = zox_get(e, MaterialGPULink);\
        if (!material || !material->value) continue;\
        zox_each_o(T, data);\
        *data = create_##T(material->value);\
    zox_each_end()
