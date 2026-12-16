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
