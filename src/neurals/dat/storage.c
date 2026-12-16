// Immutable graph buffers outlive the brain that supplied them. A header is
// allocated with the payload, and ECS copies retain the same buffer.
typedef union {
    unsigned references;
    double alignment;
} neural_buffer;

static inline void* neural_buffer_new(size_t bytes) {
    if (!bytes || bytes > SIZE_MAX - sizeof(neural_buffer)) {
        return NULL;
    }
    neural_buffer* header = zox_malloc(sizeof(*header) + bytes);
    if (!header) {
        return NULL;
    }
    header->references = 1;
    return header + 1;
}

static inline void neural_buffer_retain(const void* value) {
    if (value) {
        neural_buffer* header = (neural_buffer*) value - 1;
        __atomic_add_fetch(&header->references, 1, __ATOMIC_RELAXED);
    }
}

static inline void neural_buffer_release(const void* value) {
    if (value) {
        neural_buffer* header = (neural_buffer*) value - 1;
        if (!__atomic_sub_fetch(&header->references, 1, __ATOMIC_ACQ_REL)) {
            zox_free(header);
        }
    }
}

#define zoxc_neural_shared(T, type) \
typedef struct { type* value; int length; } T; \
zoxc_custom(T); \
ECS_CTOR(T, ptr, { *ptr = (T) { 0 }; }) \
static inline void dispose_##T(T* ptr) { \
    neural_buffer_release(ptr->value); \
    *ptr = (T) { 0 }; \
} \
ECS_DTOR(T, ptr, { dispose_##T(ptr); }) \
ECS_MOVE(T, dst, src, { \
    if (dst != src) { \
        dispose_##T(dst); \
        *dst = *src; \
        *src = (T) { 0 }; \
    } \
}) \
ECS_COPY(T, dst, src, { \
    if (dst != src) { \
        neural_buffer_retain(src->value); \
        dispose_##T(dst); \
        *dst = *src; \
    } \
}) \
static inline void initialize_##T(T* ptr, int length) { \
    ptr->value = neural_buffer_new((size_t) length * sizeof(type)); \
    ptr->length = ptr->value ? length : 0; \
}

typedef struct {
    uint* sources;
    float* weights;
    int length;
} NeuralConnections;
zoxc_custom(NeuralConnections);

ECS_CTOR(NeuralConnections, ptr, { *ptr = (NeuralConnections) { 0 }; })

static inline void dispose_NeuralConnections(NeuralConnections* edges) {
    neural_buffer_release(edges->sources);
    if (edges->weights) {
        zox_free(edges->weights);
    }
    *edges = (NeuralConnections) { 0 };
}

ECS_DTOR(NeuralConnections, ptr, { dispose_NeuralConnections(ptr); })
ECS_MOVE(NeuralConnections, dst, src, {
    if (dst != src) {
        dispose_NeuralConnections(dst);
        *dst = *src;
        *src = (NeuralConnections) { 0 };
    }
})
ECS_COPY(NeuralConnections, dst, src, {
    if (dst != src) {
        float* weights = src->length ? zox_malloc(src->length * sizeof(float)) : NULL;
        dispose_NeuralConnections(dst);
        if (weights) {
            memcpy(weights, src->weights, src->length * sizeof(float));
            neural_buffer_retain(src->sources);
            *dst = (NeuralConnections) { src->sources, weights, src->length };
        }
    }
})

static inline void initialize_NeuralConnections(NeuralConnections* edges, int length) {
    if (length > 0) {
        edges->sources = neural_buffer_new(length * sizeof(uint));
        edges->weights = zox_malloc(length * sizeof(float));
        if (!edges->sources || !edges->weights) {
            dispose_NeuralConnections(edges);
        } else {
            edges->length = length;
        }
    }
}

static inline neural_connection neural_connection_at(const NeuralConnections* edges, int slot) {
    return (neural_connection) { edges->sources[slot], edges->weights[slot] };
}

static inline void neural_initialize_edge(NeuralConnections* edges, int slot, neural_connection edge) {
    edges->sources[slot] = edge.source;
    edges->weights[slot] = edge.weight;
}
