// a vox lit as a block is (colored3D_faces): each face blends its 4 corner lights, as the terrain lights that block's
//  faces, so a vox standing in for a block (a cracked block's) matches the terrain round it; the meshes linking it
//  (MaterialLink) draw with it, each with its FaceLights
entity material_colored3D_faces;

typedef struct {
    MaterialColored3D colored;  // the same mesh data and uniforms as colored3D
    gint model_matrix;
    gint cube;
    gint sky_lights;
    gint block_lights;
} MaterialColoredFaces3D;
zoxc_custom(MaterialColoredFaces3D);

// a vox's block and its faces' corner lights (colored3D_faces.frag), 0 to 1: a face's corners along its two axes --,
//  -+, ++, +- (x y z w), faces in direction_* order
typedef struct {
    float4 cube;        // the block's centre (xyz) and size (w)
    float4 sky[6];      // the sky's light
    float4 block[6];    // blocks' light (glow stones, lamps)
} FaceLights;
zoxc_custom(FaceLights);

MaterialColoredFaces3D create_MaterialColoredFaces3D(guint material) {
    return (MaterialColoredFaces3D) {
        .colored = create_MaterialColored3D(material),
        .model_matrix = zox_gpu_get_material_property(material, "model_matrix"),
        .cube = zox_gpu_get_material_property(material, "cube"),
        .sky_lights = zox_gpu_get_material_property(material, "sky_lights"),
        .block_lights = zox_gpu_get_material_property(material, "block_lights")
    };
}

entity spawn_material_colored3_faces(ecs *world) {
    material_colored3D_faces = spawn_material_request(world, "material_colored3D_faces", "colored3D_faces.vert", "colored3D_faces.frag");
    if (material_colored3D_faces) {
        zox_add(material_colored3D_faces, MaterialColoredFaces3D);
    }
    return material_colored3D_faces;
}

static void material_colored3D_faces_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialColoredFaces3D data = create_MaterialColoredFaces3D(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialColoredFaces3D, data);
    }
}

// sets a mesh's face lights on its material (bound), by its uniforms' locations: cheap with many cracked blocks
static inline void colored3D_faces_set(const MaterialColoredFaces3D* attributes, const FaceLights* lights, float4x4 model) {
    zox_gpu_float4x4(attributes->model_matrix, model);
    zox_gpu_float4(attributes->cube, lights->cube);
    zox_gpu_float4_array(attributes->sky_lights, lights->sky, 6);
    zox_gpu_float4_array(attributes->block_lights, lights->block, 6);
}
