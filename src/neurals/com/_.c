zox_tag(Brain);
zox_tag(BinaryBrain);
zox_tag(Neuron);
zox_tag(NeuralCluster);
zox_tag(InputNeuron);
zox_tag(OutputNeuron);
zox_tag(BrainLink);
zoxc_uint(NeuronId);
zoxc_uint(NeuralSlot);
zoxc_float(Signal);
zoxc_int2(NeuralIncoming);
zoxc_arrayd(NeuralSignals, float)
zoxc_arrayd(NeuralNeurons, int)
zoxc_arrayd(NeuralConnections, neural_connection)
zoxc_float(NeuralLearningRate);
zoxc_float(NeuralTraceDecay);
zoxc_arrayd(NeuralTraces, neural_trace)
zoxc_arrayd(NeuralGradients, float)
zoxc_arrayd(NeuralPrevious, neural_previous)
zoxc_arrayd(NeuralMemory, neural_memory)
zoxc_arrayd(NeuralModulators, neural_modulator)

typedef struct {
    neural_cluster_policy policy;
    uint16_t elapsed;
    byte activity;
    byte rank;
    byte evaluated;
} NeuralClusterSchedule;
zoxc_custom(NeuralClusterSchedule);

typedef struct {
    uint budget;
    uint cursor;
    byte phase;
} NeuralSchedule;
zoxc_custom(NeuralSchedule);

// A stable cluster ID and its cached slot in the brain's ordered children.
zoxc_arrayd(NeuralScheduledClusters, uint2)
zoxc_arrayd(NeuralIdentities, neural_identity)

typedef struct {
    neural_growth_limits limits;
    uint next_id;
    uint seed;
    uint samples;
    uint ticks;
    uint last_added;
    byte grew;
    float performance;
    float window;
    byte measured;
} NeuralGrowth;
zoxc_custom(NeuralGrowth);

void zox_components_neurals(ecs* world) {
    zoxd_tag(Brain);
    zoxd_tag(BinaryBrain);
    zoxd_tag(Neuron);
    zoxd_tag(NeuralCluster);
    zoxd_tag(InputNeuron);
    zoxd_tag(OutputNeuron);
    zoxd_nf_link(BrainLink);
    zoxd_uint(NeuronId);
    zoxd_uint(NeuralSlot);
    zoxd_float(Signal);
    zoxd_int2(NeuralIncoming);
    zoxd_arrayd(NeuralSignals);
    zoxd_arrayd(NeuralNeurons);
    zoxd_arrayd(NeuralConnections);
    zoxd_float(NeuralLearningRate);
    zoxd_float(NeuralTraceDecay);
    zoxd_arrayd(NeuralTraces);
    zoxd_arrayd(NeuralGradients);
    zoxd_arrayd(NeuralPrevious);
    zoxd_arrayd(NeuralMemory);
    zoxd_arrayd(NeuralModulators);
    zoxd(NeuralClusterSchedule);
    zoxd(NeuralSchedule);
    zoxd_arrayd(NeuralScheduledClusters);
    zoxd_arrayd(NeuralIdentities);
    zoxd(NeuralGrowth);
}
