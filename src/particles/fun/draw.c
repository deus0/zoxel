#if defined(zox_disable_particles_gpu_instancing) || defined(zox_disable_instancing)
#define particles_instanced 0    // points in one draw still, their meshes not drawn
#else
#define particles_instanced 1
#endif

// a table's particles drawn in one instanced draw: points, or a mesh's (MeshLink), in 3D and 2D the same way
typedef struct {
    const void* columns[particle_columns_count];    // NULL what they haven't: read as zeros
    int count;
    float unit;         // a size 1 particle's: a point's pixels at depth 1, a mesh's scale
    float depth;        // added to their z
    float opacity;
} ParticlesDraw;

static inline void particle_columns_begin(const MaterialParticle* at, const ParticleBuffers* buffers,
    const ParticlesDraw* draw, byte divisor)
{
    for (int i = 0; i < particle_columns_count; i++) {
        if (at->columns[i] < 0 || !draw->columns[i]) {
            continue;
        }
        const byte floats = particle_column_types[i].floats;
        zox_gpu_bind_buffer_array(buffers->value[i]);
        zox_gpu_set_buffer_array(draw->columns[i], draw->count * (floats ? floats * sizeof(float) : sizeof(color)));
        if (floats) {
            zox_gpu_set_attribute_floatx(at->columns[i], (void*) 0, floats);
        } else {
            zox_gpu_set_attribute_color(at->columns[i], (void*) 0);
        }
        zox_gpu_enable_attribute(at->columns[i]);
        zox_gpu_attribute_divisor(at->columns[i], divisor);
    }
    zox_gpu_bind_buffer_array(0);
}

static inline void particle_columns_end(const MaterialParticle* at, const ParticlesDraw* draw) {
    for (int i = 0; i < particle_columns_count; i++) {
        if (at->columns[i] >= 0 && draw->columns[i]) {
            zox_gpu_attribute_divisor(at->columns[i], 0);
            zox_gpu_disable_attribute(at->columns[i]);
        }
    }
}

// mesh: 0 for points
void particles_draw(ecs* world, entity mesh, const ParticlesDraw* draw) {
    const entity material = mesh ? material_particle_mesh : material_particle;
    if (!zox_valid(material) || (mesh && (!zox_has(mesh, MeshRenderCount) || !zox_getv(mesh, MeshRenderCount)))) {
        return;     // not uploaded yet
    }
    const MaterialParticle* at = zox_get(material, MaterialParticle);
    const ParticleBuffers* buffers = zox_get(material, ParticleBuffers);
    if (!buffers->value[0]) {
        return;
    }
    zox_gpu_enable_blend();
    zox_gpu_material(zox_getv(material, MaterialGPULink));
    zox_gpu_float4x4(at->camera_matrix, render_camera_matrix);
    zox_gpu_float(at->unit, draw->unit);
    zox_gpu_float(at->opacity, draw->opacity);
    if (mesh) {
        zox_gpu_float(at->depth, draw->depth);
        zox_gpu_float(at->lit, draw->columns[particle_column_block_brightness] != NULL);
        const int indices = particles_instanced ? bind_colored_mesh(world, mesh, at->vertex_position, at->vertex_color) : 0;
        if (indices) {
            zox_gpu_set_depth_mask(0);      // as see through things: one written over an outlined model drew a line round it
            particle_columns_begin(at, buffers, draw, 1);
            zox_gpu_render_triangles_instanced(indices, draw->count);
            particle_columns_end(at, draw);
            unbind_colored_mesh(at->vertex_position, at->vertex_color);
            zox_gpu_set_depth_mask(1);
        }
    } else {
        zox_gpu_enable_points();
        particle_columns_begin(at, buffers, draw, particles_instanced);
        if (particles_instanced) {
            zox_gpu_render_points_instanced(draw->count);
        } else {
            zox_gpu_render_points(draw->count);
        }
        particle_columns_end(at, draw);
    }
    zox_disable_material();
    zox_gpu_disable_blend();
}
