static byte neural_prefabs_ready(ecs* world) {
    return zox_valid(prefab_brain) && zox_valid(prefab_neuron) && zox_valid(prefab_connection);
}

static void neural_reward_check(ecs* world) {
    const byte dna[] = { 1, 128, 128 };
    const entity genome = spawn_genome(world, dna, sizeof(dna));
    const entity brain = spawn_binary_brain(world, genome);
    const entity sibling = spawn_binary_brain(world, genome);
    const float sensors[] = { 1, -0.5f };
    const float probability = binary_brain_probability(world, brain, sensors);
    zox_tst_check(probability == 0.5f, "neutral weights should give equal odds");
    binary_brain_reinforce(world, brain, sensors, 1, probability, 1, 0.5f);
    const BrainLinks* links = zox_get(brain, BrainLinks);
    const entity edge = links->value[0];
    zox_tst_check(zox_getv(edge, Weight) == 0.25f &&
        zox_getv(links->value[1], Weight) == -0.125f, "incorrect policy gradient");
    zox_tst_check(zox_get_link(world, brain, GenomeLink) == genome &&
        zox_get(genome, Genome)->value[1] == 128 &&
        binary_brain_probability(world, sibling, sensors) == 0.5f, "birth weights changed");
    binary_brain_reinforce(world, brain, sensors, 0, 0.5f, 0, 0.5f);
    zox_tst_check(zox_getv(edge, Weight) == 0.25f, "neutral outcome changed weight");
    binary_brain_reinforce(world, brain, sensors, 1, 0.5f, -1, 0.5f);
    zox_tst_check(zox_getv(edge, Weight) == 0, "penalty failed to reverse update");
    zox_delete(brain);
    zox_tst_check(!zox_valid(edge) && zox_valid(genome) && zox_valid(sibling), "brain ownership");
}

static void neural_avoidance_check(ecs* world) {
    enum { population = 12, rounds = 96 };
    entity brains[population];
    uint rng = 1741;
    for (int i = 0; i < population; i++) {
        const byte dna[] = { 1, 120 + i, 136 - i };
        brains[i] = spawn_binary_brain(world, spawn_genome(world, dna, sizeof(dna)));
    }
    // Each step starts at the fork. One lane is blocked one cell ahead.
    // The action moves into a lane, and the resulting collision supplies feedback.
    for (int step = 0; step < rounds; step++) {
        const int blocked = step % 2;
        const float sensors[] = { blocked == 0, blocked == 1 };
        for (int i = 0; i < population; i++) {
            const float right = binary_brain_probability(world, brains[i], sensors);
            rng = rng * 1664525u + 1013904223u;
            const byte lane = (rng >> 8) * (1.0f / 16777216.0f) < right;
            const float reward = lane == blocked ? -1 : 1;
            binary_brain_reinforce(world, brains[i], sensors, lane, right, reward, 0.4f);
        }
    }
    for (int i = 0; i < population; i++) {
        const float left_blocked[] = { 1, 0 };
        const float right_blocked[] = { 0, 1 };
        zox_tst_check(binary_brain_probability(world, brains[i], left_blocked) > 0.85f &&
            binary_brain_probability(world, brains[i], right_blocked) < 0.15f,
            "individual %i did not learn both clear lanes", i);
    }
}

static void zox_tsts_neurals(void) {
    zox_tst_add("neural_reward", neural_prefabs_ready, neural_reward_check, 15);
    zox_tst_add("neural_avoidance", neural_prefabs_ready, neural_avoidance_check, 15);
}
