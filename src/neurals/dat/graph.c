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
    neural_mod_property_count,
} neural_mod_property;

typedef struct {
    uint source;
    uint target;
    float weight;
    neural_mod_property property;
} neural_modulator;
