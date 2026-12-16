// A neuron ID is its slot in the brain's signal array.
typedef struct {
    uint source;
    float weight;
} neural_connection;

typedef enum {
    neural_input,
    neural_individual,
    neural_output,
    neural_cluster,
} neural_group_kind;

// Consecutive IDs share a group. Individual groups spawn one entity per ID.
typedef struct {
    int count;
    neural_group_kind kind;
} neural_group;

// Only plastic edges have a trace. Slots index the destination owner's edges.
typedef struct {
    int edge;
    float value;
} neural_trace;

// Delayed descriptors encode a source neuron ID. Compiled edges use the
// same flag with an index into the sparse previous-tick array instead.
#define neural_delayed_bit (1u << 31)
#define neural_activation_limit 1024.0f

typedef struct {
    uint neuron;
    float value;
} neural_previous;

typedef struct {
    uint neuron;
    float persistence;
    float threshold;
} neural_memory;

// OR this flag into a target cluster's first neuron ID to regulate its range.
#define neural_mod_cluster_bit (1u << 31)

typedef enum {
    neural_mod_sensitivity,
    neural_mod_threshold,
    neural_mod_rate,
    neural_mod_persistence,
    neural_mod_excitation,
    neural_mod_activity,
    neural_mod_attention,
    neural_mod_property_count,
} neural_mod_property;

typedef struct {
    uint source;
    uint target;
    float weight;
    neural_mod_property property;
} neural_modulator;

// Only opted-in clusters have scheduling state. Periods are in brain ticks.
typedef enum {
    neural_cluster_dormant,
    neural_cluster_reduced,
    neural_cluster_active,
} neural_cluster_activity;

typedef struct {
    float baseline;
    float sleep_threshold;
    float wake_threshold;
    float active_threshold;
    uint16_t active_period;
    uint16_t reduced_period;
    byte priority;
} neural_cluster_policy;

typedef struct {
    uint neurons;
    uint connections;
    size_t bytes;
    uint interval;
    uint seed;
} neural_growth_limits;

typedef enum {
    neural_add_neuron,
    neural_remove_neuron,
    neural_add_connection,
    neural_remove_connection,
    neural_split_connection,
} neural_edit_kind;

// Public IDs stay stable across compaction. A cluster is named by its ECS
// entity. An edge is addressed by destination ID and incoming ordinal.
typedef struct {
    neural_edit_kind kind;
    entity cluster;
    uint destination;
    uint ordinal;
    neural_connection connection;
    byte plastic;
} neural_edit;

typedef struct {
    uint id;
    byte activity;
} neural_identity;

typedef enum {
    neural_activation_linear,
    neural_activation_relu,
    neural_activation_tanh,
} neural_activation_kind;

// Sparse by neuron. Setup names stable IDs, compiled settings use slots.
typedef struct {
    uint neuron;
    float bias;
    neural_activation_kind kind;
} neural_activation;
