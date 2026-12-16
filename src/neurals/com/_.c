#include "storage.c"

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
zoxc_neural_shared(NeuralNeurons, int)
zoxc_float(NeuralLearningRate);
zoxc_float(NeuralTraceDecay);
zoxc_arrayd(NeuralTraces, neural_trace)
zoxc_arrayd(NeuralGradients, float)
zoxc_arrayd(NeuralPrevious, neural_previous)
zoxc_neural_shared(NeuralMemory, neural_memory)
zoxc_neural_shared(NeuralModulators, neural_modulator)
zoxc_neural_shared(NeuralActivations, neural_activation)

typedef struct {
    float baseline;
    float sleep_threshold;
    float wake_threshold;
    float active_threshold;
    uint16_t active_period;
    uint16_t reduced_period;
    uint16_t elapsed;
    byte priority;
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

// A cluster's dense neuron offset and its cached ordered-child position.
zoxc_arrayd(NeuralScheduledClusters, uint2)
zoxc_arrayd(NeuralIdentities, neural_identity)

typedef struct {
    neural_growth_limits limits;
    uint next_id;
    uint seed;
    uint samples;
    uint ticks;
    uint last_added;
    float performance;
    float window;
    byte grew;
    byte measured;
} NeuralGrowth;
zoxc_custom(NeuralGrowth);

static void zox_components_neurals(ecs* world) {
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
    zoxd_arrayd(NeuralActivations);
    zoxd(NeuralClusterSchedule);
    zoxd(NeuralSchedule);
    zoxd_arrayd(NeuralScheduledClusters);
    zoxd_arrayd(NeuralIdentities);
    zoxd(NeuralGrowth);
}
