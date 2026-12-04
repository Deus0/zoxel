// Pilot genome layout: format 1, then one offset-binary birth weight per
// sensor. Sensor order is the order of the incoming edges on the one output.
entity spawn_binary_brain(ecs* world, entity genome_entity) {
    if (!zox_valid(genome_entity) || !zox_has(genome_entity, Genome)) {
        return 0;
    }
    const Genome* genome = zox_get(genome_entity, Genome);
    if (genome->length < 2 || genome->length > 256 || genome->value[0] != 1) {
        return 0;
    }
    const int count = genome->length - 1;
    entity brain = spawn_brain(world, prefab_brain);
    zox_link(world, brain, GenomeLink, genome_entity);
    entity output = spawn_neuron(world, prefab_neuron, brain, (float2) { 1, 0 });
    zox_add(output, OutputNeuron);
    BrainOutputs* outputs = zox_get_mut(brain, BrainOutputs);
    resize_BrainOutputs(outputs, 1);
    if (outputs->length != 1) {
        zox_delete(brain);
        return 0;
    }
    outputs->value[0] = output;
    BrainInputs* inputs = zox_get_mut(brain, BrainInputs);
    BrainLinks* links = zox_get_mut(brain, BrainLinks);
    resize_BrainInputs(inputs, count);
    resize_BrainLinks(links, count);
    if (inputs->length != count || links->length != count) {
        zox_delete(brain);
        return 0;
    }
    for (int i = 0; i < count; i++) {
        entity input = spawn_neuron(world, prefab_neuron, brain, (float2) { 0, i });
        zox_add(input, InputNeuron);
        const float weight = ((int) genome->value[i + 1] - 128) / 32.0f;
        entity edge = spawn_connection(world, prefab_connection, brain, input, output, weight);
        zox_set_parent(world, edge, brain);
        inputs->value[i] = input;
        links->value[i] = edge;
    }
    return brain;
}

// Probability of action 1. Both actions share the same linear score.
float binary_brain_probability(ecs* world, entity brain, const float* sensors) {
    const BrainLinks* links = zox_get(brain, BrainLinks);
    float score = 0;
    for (int i = 0; i < links->length; i++) {
        score += sensors[i] * zox_getv(links->value[i], Weight);
    }
    return sigmoid(score);
}

// Use the observation and probability saved when the credited action was sampled.
// For a Bernoulli policy, d log P(action) / d score = action - probability.
void binary_brain_reinforce(ecs* world, entity brain, const float* sensors,
    byte action, float probability, float reward, float rate)
{
    const BrainLinks* links = zox_get(brain, BrainLinks);
    const float update = rate * reward * (action - probability);
    for (int i = 0; i < links->length; i++) {
        Weight* weight = zox_get_mut(links->value[i], Weight);
        weight->value = clampf(weight->value + update * sensors[i], -8, 8);
    }
}
