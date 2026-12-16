zox_tag(Brain);
zox_tag(BinaryBrain);
zox_tag(Neuron);
zox_tag(NeuralCluster);
zox_tag(InputNeuron);
zox_tag(OutputNeuron);
zox_tag(BrainLink);
zoxc_uint(NeuronId);
zoxc_float(Signal);
zoxc_int2(NeuralIncoming);
zoxc_arrayd(NeuralSignals, float)
zoxc_arrayd(NeuralNeurons, int)
zoxc_arrayd(NeuralConnections, neural_connection)

void zox_components_neurals(ecs* world) {
    zoxd_tag(Brain);
    zoxd_tag(BinaryBrain);
    zoxd_tag(Neuron);
    zoxd_tag(NeuralCluster);
    zoxd_tag(InputNeuron);
    zoxd_tag(OutputNeuron);
    zoxd_nf_link(BrainLink);
    zoxd_uint(NeuronId);
    zoxd_float(Signal);
    zoxd_int2(NeuralIncoming);
    zoxd_arrayd(NeuralSignals);
    zoxd_arrayd(NeuralNeurons);
    zoxd_arrayd(NeuralConnections);
}
