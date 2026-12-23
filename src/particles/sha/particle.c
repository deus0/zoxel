// particles' materials, points' and meshes': entities (restored with the rest), where they read a particle's values and
//  the buffers those are sent in components on them

// a particle's values, each a component's column sent as it is in its table; a 2D particle has the 2s
typedef enum {
    particle_column_position,
    particle_column_position2,
    particle_column_rotation,
    particle_column_rotation2,
    particle_column_size,
    particle_column_color,
    particle_column_alpha,
    particle_column_brightness,
    particle_column_block_brightness,
    particle_columns_count
} ParticleColumn;

typedef struct {
    const char* name;       // its attribute in the shaders, one a shader hasn't isn't sent
    byte floats;            // 0 a colour, 4 bytes
} particle_column_type;
static const particle_column_type particle_column_types[particle_columns_count] = {
    { "position", 3 }, { "position2", 2 }, { "rotation", 4 }, { "rotation2", 1 }, { "size", 1 }, { "color", 0 },
    { "alpha", 1 }, { "brightness", 1 }, { "block_brightness", 1 }
};

typedef struct {
    gint columns[particle_columns_count];
    gint vertex_position;       // a mesh's
    gint vertex_color;
    gint camera_matrix;
    gint unit;
    gint depth;
    gint opacity;
    gint lit;
} MaterialParticle;
zoxc_custom(MaterialParticle);

typedef struct {
    guint value[particle_columns_count];
} ParticleBuffers;
zoxc_custom(ParticleBuffers);

MaterialParticle create_MaterialParticle(guint material) {
    MaterialParticle data = {
        .vertex_position = zox_gpu_get_material_attribute(material, "vertex_position"),
        .vertex_color = zox_gpu_get_material_attribute(material, "vertex_color"),
        .camera_matrix = zox_gpu_get_material_property(material, "camera_matrix"),
        .unit = zox_gpu_get_material_property(material, "unit"),
        .depth = zox_gpu_get_material_property(material, "depth"),
        .opacity = zox_gpu_get_material_property(material, "opacity"),
        .lit = zox_gpu_get_material_property(material, "lit")
    };
    for (int i = 0; i < particle_columns_count; i++) {
        data.columns[i] = zox_gpu_get_material_attribute(material, particle_column_types[i].name);
    }
    return data;
}

entity material_particle = 0;
entity material_particle_mesh = 0;

static entity spawn_material_particle(ecs* world, const char* name, const char* vert) {
    const entity e = spawn_material_request(world, name, vert, "particle3D.frag");
    if (e) {
        zox_add(e, MaterialParticle);
        const ParticleBuffers none = { 0 };
        zox_set_data(e, ParticleBuffers, none);
    }
    return e;
}

static void create_particle_buffers(ParticleBuffers* buffers) {
    for (int i = 0; i < particle_columns_count; i++) {
        buffers->value[i] = zox_gpu_create_buffer();
    }
}

static void material_particle_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const MaterialParticle data = create_MaterialParticle(zox_getv(e, MaterialGPULink));
        zox_set_data(e, MaterialParticle, data);
        ParticleBuffers buffers;
        create_particle_buffers(&buffers);
        zox_set_data(e, ParticleBuffers, buffers);
    }
}

// the buffers are plain gl ones: let go of with the gpu, made again with it
static void gpu_dispose_particles_event(iter* it) {
    zox_sys_world();
    zox_each_begin(ParticleBuffers);
        zox_each_o(ParticleBuffers, buffers);
        for (int j = 0; j < particle_columns_count; j++) {
            zox_gpu_dispose_buffer(buffers->value[j]);
            buffers->value[j] = 0;
        }
    zox_each_end();
}

static void gpu_restore_particles_event(iter* it) {
    zox_sys_world();
    zox_gpu_relocate(MaterialParticle);
    zox_each_begin(ParticleBuffers);
        zox_each_o(ParticleBuffers, buffers);
        create_particle_buffers(buffers);
    zox_each_end();
}
