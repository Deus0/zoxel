# Genetics and learned movement for Smart NPCs

When a realm opens for the first time, its Smart NPCs already have ancestors. Realm generation breeds populations across several simulated generations. Each survivor’s DNA string encodes its body shape, neural structure and inherited memories. Those memories are the brain’s initial connection weights. During play, rewards and punishments shape how that individual moves. The existing AI supplies a goal and the brain supplies the character’s stick input. The wider controller refactor stays in the [movement plan](movement.md).

## Implemented learning prototype

The genetics module owns a `Genome` byte array on a separate entity. A binary-action brain links to that entity with `GenomeLink` and instantiates the existing brain, neuron and connection prefabs. Each connection has its own floating-point `Weight`. The prototype encoding uses format byte 1 followed by one birth-weight byte per sensor. The larger body-and-circuit record format below is a proposal and will need its own version.

Run `bash bsh/tst.sh neural_reward` for the numeric update and ownership checks, and `bash bsh/tst.sh neural_avoidance` for a seeded population of twelve brains learning a two-lane avoidance task. These exercise immediate reinforcement in simulation. Breeding, delayed credit and the live character motor are later integration steps. [Binary policy](../../src/neurals/fun/binary_brain.c) · [Learning tests](../../src/neurals/tst/_.c)

## What a child inherits

Extend the genetics module’s packed genome storage with founder generation, crossover and mutation. Neurals owns decoding neural genes into an executable graph and evaluating it. The game chooses which NPC kinds breed together, the conditions they encounter and which outcomes matter. This follows Shiffman’s population loop of variation, evaluation, selection and reproduction. [Genetics module](../../src/genetics/_.c) · [Evolutionary Computing](https://natureofcode.com/genetic-algorithms/) · [Neuroevolution](https://natureofcode.com/neuroevolution/)

Use one compact, versioned DNA string with deterministic rules for growing both structures. For example, one body instruction can specify a mirrored pair of legs, their attachment slots, part template and scale. The body builder expands it into left and right parts and assembles them through the existing slot tree. A neural instruction can likewise repeat a small circuit and supply a shared starting weight, with sparse overrides for connections that differ. Changing the leg scale in one place then changes both legs in the offspring. [Body assembly](../tech/body_equips.md)

Give inherited instructions stable IDs. Derive each expanded part or connection ID from its instruction and its location within the repeated pattern. This lets breeding align corresponding traits and lets an inherited weight override address one connection in a repeated circuit. Decode and validate both structures before instancing an NPC.

| At birth | During life | At breeding |
|---|---|---|
| Body instructions grow the parts and set their proportions. | The body supplies the bounds used for movement and collisions. | Cross corresponding body instructions and preserve their attachment points. |
| Node and connection genes build the graph. | The graph evaluates observations. | Cross matching genes by ID. Copy a unique connection with its required nodes. |
| Starting weights express instincts on the first decision. | Plastic connections accumulate individual weight changes. A zero learning rate fixes a connection. | For eligible genes, fold a bounded fraction of the parent's learned change into the inherited starting weight. Other genes pass on their DNA values. |

For example, a lineage can start with a tendency to slow down at a wall. One NPC may then learn to turn right there. Its young can inherit a weaker right-turn tendency if the relevant connection permits it. The parent's particular wall, target and recent action history belong to that individual's experience.

Apply mutation at breeding. Most instructions pass through unchanged. A parameter mutation nudges a proportion or starting weight by a small bounded amount. Structural mutations are rarer and local, so larger changes in form and wiring accumulate across generations. In play, reward updates can change the living brain after a single experience. A structural mutation can split an edge with a hidden neuron or add a forward connection. Begin with small feed-forward graphs. After crossover and mutation, verify valid endpoints, reachable action outputs, acyclic ordering and size limits. Fall back to a valid parent genome if a breeding attempt exhausts its bounded retries.

## Packed DNA and development

Store the genome as `zoxc_arrayd(Genome, byte)` on the persistent individual. The array length gives the exact byte count. Proposed full-format budget: aim for 64–128 bytes per founder and cap an offspring at 256 bytes. Measure that budget against actual generated bodies and brains. Compression comes from referencing reusable part and circuit templates, expanding repeats, and quantizing parameters. Breeding still has access to individual instructions. [Existing byte-array components](../../src/vegetation/com/_.c)

Start the array with one format-version byte and one template-set version byte. Follow with records ordered by stable gene ID. Each begins with a one-byte opcode and an unsigned variable-length gene ID (seven payload bits per byte, high bit means continue). The opcode determines the operand count. Template indices and repeat counts fit in a byte. References to other genes use the same variable-length encoding as IDs.

| Proposed record | Operands | What the decoder builds |
|---|---|---|
| Part | Parent gene ID (0 for root), slot, part template, symmetry flags, scale | One attachment or a mirrored pair. The template maps the slot to its counterpart. Scale 128 means template size. |
| Circuit | Circuit template, repeat count, signed starting weight, plasticity flags | A versioned template defines its ports, nodes and internal edges. Each copy has its own activations and weights. |
| Wire | Source and destination gene IDs, one-byte port selector for each, signed starting weight, plasticity flags | A connection between two expanded ports. Each selector identifies a copy and a port using the template layout. |
| Weight override | Circuit gene ID, copy index, internal edge index, signed starting weight | A different birth weight for one expanded edge. External wires carry their birth weights inline. |

For example, a mirrored part with a one-byte ID and a one-byte parent reference costs seven bytes including the opcode. The two expanded legs still occupy seven inherited bytes. Use signed weight codes from −127 to 127 in units of 1/32. Reserve −128. Use one flag bit for passing on learned changes and seven bits for a learning-rate index, with zero fixed. Pin part and circuit template meanings to their version so saved DNA continues to grow the same individual.

**Decode in two passes.** First read records within the array bounds and index their IDs. Count the expanded parts, neurons and edges before allocating scratch space. Then resolve references, expand mirrored parts and repeated circuits, apply overrides and topologically sort the neural graph. Reject unknown versions, duplicate IDs, missing ports, cyclic attachments or wires, and expansions over the configured limits. Use stable ID order to break ties in the sort. Decoding takes linear work in the packed and expanded sizes with indexed references and a deterministic traversal. Realm trials need only body dimensions and the compiled graph. Live spawning consumes the same decoded description to assemble slots and the private brain.

## Breeding algorithm

As initial tuning, try 32 individuals per kind for eight generations. Score everyone against the same seeded trials for that generation. Copy two survivors by fitness, breaking ties by stable individual ID. For each remaining slot draw three candidates and take the fittest as one parent. Repeat for a distinct second parent when available. Keep the old cohort readable until every offspring has been produced. Tournament size controls selection pressure and the generation count controls startup cost.

Merge the parents' sorted gene records by ID. For a matching gene, choose one parent's complete record with a seeded coin flip. Start with the fitter parent's unmatched genes, then sample compatible additions from the other parent together with their dependencies. Allocate structural gene IDs from a realm innovation table keyed by the ancestral gene and edit (for example, splitting the same wire). This lets later crosses recognize the same structural change in two siblings. Assign new IDs in deterministic offspring order.

For an eligible connection from the chosen parent, calculate the child's birth weight as `quantize(birth + fraction * (learned - birth))`, clamped to the encoding range. Start with a proposed fraction of one quarter. Encode a template-edge exception only when its quantized value differs from the template default. If the genome is full, retain the strongest eligible exceptions that fit, with edge ID as the tie-breaker. Keep lifetime weights at floating-point precision between births. Normal learning leaves the individual's inherited bytes intact.

For initial mutation tuning, give each birth a 1-in-8 chance of moving one parameter by one encoding step, and a separate 1-in-256 chance of one structural edit. A structural edit could insert a one-unit circuit into a wire while preserving the original ports. Validate edits with the same decoder used at spawn. Measure variation over many seeded lineages before tuning either rate.

## Breed a realm population

1. After realm character kinds exist, seed a founder population per participating kind. Derive random streams from the realm seed, kind, generation and individual slot so spreading work across frames produces the same population. [Realm stages](../../src/realms/dat/generate_realm.c) · [Character generation](../../gam/zoxel/sys/characters.c)
2. Run short steering trials on compact population records during realm generation. Decode both the body and brain for each trial. Use the gameplay graph evaluator and learning rule with a cheap ground-plane simulation that uses the decoded body width for obstacle clearance. Give each candidate the same mix of open ground and obstacles. Score arrivals and time spent stuck across trials. Reward updates change an individual's behavior during a trial. Its aggregate fitness affects its chance of breeding.
3. Carry a few survivors forward, select parents in small seeded tournaments within each kind and fill the remaining slots with offspring. Cap population size, generations, trial steps and graph size. Advance realm generation once the final cohort is ready.
4. Keep the resulting individuals under stable realm IDs. The region's existing population map determines spawn density. When a Smart spawn is due, claim an available individual of the selected kind for its home and retain that assignment across streaming. Save the roster, DNA and individual learned changes so continuing a realm restores its population. [Region population](../../src/npcs/sys/population.c)

## Give each Smart NPC a brain

Introduce the `Smart` tag on participating NPCs. When a Smart NPC is instantiated, create a private `Brain`, parent it to the NPC and point the NPC's existing single-target `BrainLink` relation at it. Make setup idempotent so reactivation retains learned weights. Parent both neurons and connections to the brain so despawning the NPC releases the whole graph. Publish the link once the graph is ready.

The neurals module already provides brain, neuron and connection prefabs, ordered `BrainInputs` and `BrainOutputs`, and weighted edges in `BrainLinks`. Decode the individual’s DNA and apply its saved lifetime weight changes by gene ID. The texture demo builds a 16-layer graph around a global `local_brain` and feeds random or uniform inputs. Gameplay needs distinct values per input and weights that survive successive decisions. [Neurals module](../../src/neurals/_.c) · [Demo builder](../../src/neurals/fun/build_test_brain.c)

## Learn from movement in play

At a fixed simulation interval, read the AI's movement request, target offset in the character's ground plane, and whether the way ahead is blocked. Evaluate the decoded graph in dependency order. For the first experiment, let the outputs score idle, forward, back, left and right. Sample an action from those scores and map it to a bounded world-space stick direction. Write that to `characters3.MoveDirection` and its heading to `characters3.FaceDirection`. Clear both when the target disappears, movement is disabled or the character reaches `MoveToBuffer`.

After the motor and physics have acted, reward progress toward the same target and penalize pushing into an obstacle. Count arrival once. If the target changes, discard the unfinished sample. For example, a villager that tries a sidestep around a wall can earn credit when the next steps bring it closer to home.

As a first learning rule, keep a short decaying trace of how the sampled actions depended on each plastic weight (the gradient of their log probability). A positive outcome raises the probability of those actions in similar conditions. A negative one lowers it. Scale updates by each gene's learning rate and bound the resulting weight changes. Reset traces between tasks. Run one evaluator per gameplay brain and exclude its graph from the demo's asynchronous signal propagation. [Neural systems](../../src/neurals/sys/_.c)

**Decision and credit calculation.** At decision time, complete the previous action's feedback first. Then evaluate the new observation in topological order, using a weighted sum and tanh for hidden nodes and linear scores for actions. Subtract the largest score before applying softmax. Sample from those probabilities using the individual's random stream. For the sampled action, reverse the graph once, starting each output gradient at `indicator(output == action) - probability[output]`. Multiply through the hidden activation derivatives. For each plastic edge, accumulate `trace = decay * trace + gradient * source_activation`. At the next outcome apply `weight = clamp(weight + learning_rate * reward * trace)`. Deliver the arrival reward before clearing the trace. Both evaluation and the reverse pass visit each edge once per decision.

## Proposed ECS components and scheduling

| Owner | Proposed data and existing components to reuse |
|---|---|
| Genetics, persistent individual | `Genome` (byte array), `IndividualId` (stable realm-local integer) and `LearnedWeights` (sparse array of expanded edge IDs and weight deltas for save/stream). Keep the individual under its realm roster when its body streams out. |
| Realm population generation | A generation job per participating kind owns `Generation`, a trial cursor and two bounded cohort buffers. Each candidate has fitness, a genome and its private trial state. Keep these temporary buffers off live characters. |
| NPC | Proposed `Smart` tag and exclusive `IndividualLink`. Reuse `BrainLink`, `MoveDirection` and `FaceDirection`. |
| Neurals, live brain | Reuse `BrainInputs`, `BrainOutputs`, `BrainLinks` and connection `Weight`. Keep compiled edge order, eligibility traces and the pending action sample on the brain. Give each weight one writer per decision. |

1. A realm-stage observer creates generation jobs once the character kinds are ready. A proposed `population_trial_system` advances a bounded number of trial steps per update. `population_breed_system` consumes a fully scored cohort once, swaps buffers and advances its generation. Publish the final cohort once per kind before advancing the realm stage.
2. A Smart NPC spawn observer resolves `IndividualLink`, decodes the genome, builds the body and publishes `BrainLink` after initialization. Saving or streaming out snapshots the learned deltas while the brain still exists.
3. A proposed `smart_move_input_system` runs after AI goal selection and before `character3_move_system`. At each decision it consumes the previous physics outcome, calls the shared learning and inference functions, and writes character intent. Between decisions it holds intent or clears it immediately if control is lost. Iterate by owner so two workers never update the same brain. Realm trials call the same functions on their own buffers.

## Route the input through characters3

The 3D character prefab already initializes both directions. Player devices write those fields in `player3d_move_system`. Their consumer, `character3_move_system` in controllers3, currently selects only `PlayerCharacter`. Extend its selection to players and Smart NPCs and run the neural input writer before that consumer. The existing motor then applies turning, acceleration and speed limits. [Character prefab](../../src/characters/characters3/pre/character.c) · [Motor registration](../../src/controllers/controllers3/sys/_.c)

For Smart NPCs, exclude the old forward push and target-turn torque so each body receives one movement command. Keep goal selection, upright balance and physics active. The old forward system also requests jumps at steps. Preserve that check using the commanded heading when enabling Smart movement on terrain. Ordinary NPCs continue through their current AI movement path until the later refactor. [NPC forward movement](../../src/ai/sys/move_forward_system.c)

## Speech as a brain output

Give the brain a second set of action outputs for speech. On a conversation turn, the dialogue system offers choices the NPC can ground in its observations. For example, seeing a slime near the gate makes a warning available. Score the available intents, including silence, then bind the chosen intent to a listener and a known subject. Movement can continue while the NPC speaks.

For a first implementation, try this inside an existing conversation. A proposed dialogue branch presents legal acts such as greet, warn or continue the current topic. A chosen warning carries the observed threat and its last known location on the dialogue process. Resolve that message to a short line such as “Watch out! There's a slime by the gate.” Switch branches through `NextNodeLink`. For a line with variable names or places, format the text on the individual process so simultaneous conversations can use the same graph safely. Existing quest branches keep responsibility for checking, giving and handing in quests. [Node processes](../tech/nodes.md) · [Realm dialogue construction](../../gam/zoxel/sys/dialogues.c)

DNA can encode starting weights that make a villager likely to warn others. To learn from conversation, associate feedback with the chosen speech act and listener for a short window. For example, a listener acknowledging a warning can reinforce warning in similar circumstances. Use a separate action trace from steering so walking toward the gate does not earn the credit for speaking. Test that a warning requires a perceived threat, silence emits no line, two simultaneous warnings retain their own subjects, and an ordinary quest conversation follows its existing branches.

### When a villager has a quest

Today an NPC receives a realm dialogue tree, and the quest tree already contains its greeting, offer, grant and hand-in paths. For a Smart villager, keep the available quest as a fact and decide **when to bring it up** at a conversation turn. Start by resolving the quest through the NPC’s assigned dialogue root and its `QuestLink`. Check the listener’s quest state before presenting an offer as a candidate. An active quest supplies a progress or hand-in topic instead. [NPC dialogue assignment](../../src/dialogues/sys/character.c) · [Quest tree](../../gam/zoxel/sys/dialogues.c)

Feed the speaker’s affection **toward this listener** into the speech policy alongside quest availability and urgency. A proposed relationship record belongs to the NPC, links to the listener’s persistent identity and holds an `Affection` value. Use a neutral default for strangers. Give an eligible offer a tunable starting bias, then let affection and urgency adjust its score among other available acts. A villager who trusts the player might ask for help immediately. The same villager might only hint at trouble to a stranger, yet ask either listener directly if the danger becomes urgent. Once the player takes up the topic, retain the selected quest on the process so the exchange stays coherent.

When the brain chooses a hint or offer, a dialogue observer builds just that exchange. Parent the generated speech and response nodes to the current process, bind their text to the actual quest, and set the process’s `NextNodeLink` to the first generated node. A hint can let the player ask what happened. An offer gives the player an accept or decline choice. On acceptance, recheck the quest state and invoke the existing give-quest action once. Declining returns to conversation and suppresses that offer for the rest of this conversation. Closing the process releases its temporary nodes. The shared realm tree remains available to other speakers. [Dialogue process](../../src/dialogues/ins/process.c) · [Node lifecycle](../tech/nodes.md)

Test the nudge by fixing all inputs except affection and comparing offer probabilities. Then force an offer and follow each response. Check that hints and declines leave the quest log untouched, acceptance grants once, and two listeners can reach different branches while talking about the same realm quest.

## System, the realm’s story director

**System** is a larger neural net that directs the main story. Give each running realm one System entity with its own `BrainLink`. Each game supplies its story beats, possible interventions and world facts. System decides when and how to set a beat in motion. An NPC brain still decides how that individual responds. Start with one authored arc and a small set of interventions so a playtest can trace a story from setup to consequence.

**Example.** An early beat calls for the player to discover what is threatening a town. System sees that the player is nearby, the threat is still active and a guard has witnessed it. It nudges the guard to bring up the threat. The guard’s speech policy combines that nudge with urgency and affection and may hint, warn or offer the quest. If the player walks past, the beat stays open. On a later turn System might schedule an encounter on the road through the game’s event handler. Discovering the threat through either route satisfies the beat. A later beat that requires a quest hand-in waits for the actual hand-in. [Quest states and actions](../../src/quests/com/_.c)

Mark quests and world events associated with a main-story beat with a distinct main-story marker color. Derive the marker from the beat link so it follows the quest from its offer through hand-in.

### How System chooses an intervention

1. **Observe.** Collect facts when something relevant changes, such as a quest handed in, a threat witnessed, or a player arriving in town. Wake System on those events and on a low-frequency simulation timer so deadlines and quiet periods also register. Feed it a bounded view of active story beats, recent interventions, elapsed time and available actors. Keep the story history on the realm across chunk streaming.
2. **Find opportunities.** Each beat declares prerequisites, a completion condition and the interventions that can advance it. Enumerate concrete candidates such as “nudge this guard about this quest,” “schedule this encounter at this road,” and “wait.” Game modules supply valid subjects, targets and places. This supports different games and changing NPC populations with the same network.
3. **Score and dispatch.** Encode realm context once and combine it with each candidate's features in a shared scoring network. This gives System a larger view than an NPC brain and lets it score any number of eligible actors with the same weights. Sample one eligible candidate, including wait, using a saved realm random stream. Bound outstanding interventions per beat and apply cooldowns so repeated evaluation cannot flood a village with offers.
4. **Resolve.** For an NPC, deliver a nudge with a topic, strength and expiry. Add its strength to the relevant eligible intent score until consumed or expired. For a world event, send a request to the owning game system, which checks conditions again before scheduling it. Record the observed result. Advance the beat only when its completion condition is true. A declined offer, vanished target or blocked event leaves room for another route.
5. **Tune.** Start with known weights that can play the example arc end to end. Record the candidates, scores, chosen intervention and eventual outcome for seeded playtests. If System learns during play later, reward meaningful beat outcomes and charge for repeated interventions. Keep the director's learning signal separate from the reward a villager receives for a conversation.

### ECS and persistence

Propose a gameplay story module above neurals and quests. Use `StoryDirector` for the ECS tag and **System** for its in-game name. Parent the director, beat instances and pending interventions to the realm. A beat carries its stable story ID, prerequisite links and progress. An intervention links to its beat, subject and optional quest and carries strength and expiry. Refer to streamed-out individuals by their stable roster IDs when saving.

A proposed `story_director_system` evaluates ready beats and emits intervention requests. Dialogue reads pending social nudges when building its next turn. World-event observers consume their own request types. A story observer records outcomes and checks beat completion. Save beat progress, pending interventions with stable IDs, their remaining lifetimes, cooldowns and the director random state. The owning handler records which intervention it has committed so loading during an encounter or quest offer cannot issue it twice.

### First end-to-end tests

- In a seeded town, give System a ready discovery beat and one eligible guard. Force a nudge and verify it raises the guard’s warning score. Have the player decline and check that the quest log and beat state still reflect what happened.
- Remove the guard before delivery. Let the nudge expire, select the road encounter, and advance the beat exactly once when the player discovers the threat. An unrelated encounter must leave the beat open.
- Save after the event is scheduled and reload before discovery. Verify one encounter, the same active beat and the same next decision as an uninterrupted run. Run two realms together and check that each System affects only its own realm.

## Proposed tests

Start with small harness cases that can run before loading a realm. Use the real character motor for the final steering check.

| Proposed case | Fixture and pass condition |
|---|---|
| `genome_decode` | Golden byte array containing a mirrored limb and a repeated circuit. Assert exact byte length, stable expanded IDs, left/right attachments and quantized weights. Reject a truncated variable-length ID, oversize repeat and cyclic wire without partially spawning anything. |
| `genome_breed` | Cross two aligned genomes with one novel wire. With learning and mutation disabled, trace every inherited record to a parent. With an eligible weight of 1 learned up to 2, a quarter inheritance yields 1.25 in the child. A fixed edge stays at 1. |
| `population_evolution` | Run one seed with one and many trial steps per update. Compare final genome bytes and IDs. Use founder and final cohorts on the same held-out layouts to measure fitness, diversity, bytes per individual and expanded graph size. |
| `neural_reward` | Use a two-action brain with known weights and a forced sampled action. Check its new probability against a hand-computed update for positive, negative and zero reward. Check that a target change discards old credit. |
| `smart_character_move` | Spawn two Smart NPCs from the same genome. Train one and check independent weights, movement through the motor, and restoration of that individual's weights after streaming and save/load. |

### Integration checks

- Spawn two Smart NPCs and one ordinary NPC. Check that only the Smart NPCs receive brains, training one leaves the other's weights intact, and deleting one removes its neurons and connections.
- Expand a compact fixture twice and compare part attachments, body bounds, neural topology and initial weights. With crossover and learning disabled, follow a seeded lineage over many births. Check that each mutation stays within its per-birth bounds and that inherited changes accumulate.
- Decode and re-encode a fixture DNA string. Cross parents with different hidden nodes and check inherited endpoints, graph bounds and reachability. A child must express its inherited instinct before its first reward.
- Generate the same seed with two generation work budgets. Compare final DNA strings and individual IDs, check for surviving variation, and measure generation time and peak population memory.
- Give identical brains opposite feedback on the same sampled action. Check that its probability moves in opposite directions on plastic edges and fixed weights stay stable. Stream one individual out and back in, then save and reload it. Check its identity and learned weights survive both paths.
- On flat ground, give a Smart NPC a target, observe the predicted direction reach the character motor, and check that the body approaches and clears its input inside the buffer. Remove a target mid-walk and check that the previous command clears. Repeat at a one-block step to cover the jump handoff.
- Run the existing `move_feel`, `npc_speed` and `npc_attacks` tests alongside the new movement case.
