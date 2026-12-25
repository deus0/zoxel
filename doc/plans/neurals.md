# Genetics and learned movement for Smart NPCs

When a realm opens for the first time, its Smart NPCs already have ancestors. Realm generation breeds populations across several simulated generations. Each survivor’s DNA string encodes its body shape, neural structure and inherited memories. Those memories are the brain’s initial connection weights. During play, rewards and punishments shape how that individual moves. The existing AI supplies a goal and the brain supplies the character’s stick input. The wider controller refactor stays in the [movement plan](movement.md).

## Implemented hybrid brain

A `Brain` owns individual `Neuron` and compact `NeuralCluster` children. Sensory inputs and outputs use individual ECS entities with `Signal` and role tags. Regulation and other specialized neurons can use the same individual representation and attach their own components. A cluster keeps an array of compact neuron records, each holding the end of its incoming edge range, and an array of weighted connections. Connections into individual neurons live in one array on the brain. Every edge uses an indexed source ID, so the same storage supports individual, cluster-local and cross-cluster connections.

The builder assigns initial brain-local IDs in feed-forward order. Editable graphs track stable IDs separately from dense evaluation slots. An individual stores its ID in `NeuronId` and a cluster stores the first ID in its range. Immediate edges start at an earlier evaluation slot. Delayed edges can start at any valid neuron. Construction validates ranges and endpoints before creating entities, and preserves the supplied order within each incoming range. IDs belong to the graph, independent of the ECS entity or cluster that hosts the neuron. Future builders can regroup consecutive IDs without rewriting connections. Runtime migration will need to preserve those IDs and update the layout at a boundary between evaluations.

The caller supplies sensory signals, runs `neural_evaluate`, then reads the outputs. Evaluation validates the brain's ordered layout, then accumulates indexed edges and publishes signals in feed-forward order. One brain-owned float array provides signal lookup by ID. Graph storage is allocated at construction and released by the existing ECS array hooks when the owning entities are deleted. Each caller serializes writes and evaluation for its brain. Linear activation is the default. Policies can transform their output scores, as the binary policy does with a sigmoid. [Graph builder](../../src/neurals/ins/brain.c) · [Evaluator](../../src/neurals/fun/evaluate.c)

Brain, cluster and individual neuron properties can be attached as ECS components or tags on the owners that use them. The compact representation keeps only an incoming offset per clustered neuron and a source ID and weight per edge. Optional properties can use separate components or arrays indexed by local neuron or edge slot on the owners that need them. A separate debug exporter writes Graphviz DOT from the compiled graph and evaluated signals. [Graph exporter](../../src/neurals/dbg/graph.c)

The genetics module still owns the `Genome` byte array and the brain links to it with `GenomeLink`. The binary policy accepts format byte 1 followed by one offset-binary birth-weight byte per sensor in the original order. The decoder copies those weights into each brain's own graph. Immediate reinforcement uses the observation and probability recorded at sampling time and changes only that brain's weights. [Binary policy](../../src/neurals/fun/binary_brain.c)

### Bias and nonlinear activation

Use `neural_set_activations` between ticks to assign a fixed bias and linear, ReLU or tanh activation to a computed neuron. Pass stable neuron IDs for editable graphs. Each setting occupies 12 bytes on the measured x86-64 build and lives in a sparse, shareable brain-owned array. The default path needs no activation array. A zero-length call restores the default settings. Evaluate again before recording credit after a change.

The bias joins the weighted sum before sensitivity, excitation, persistence and activity are applied. The evaluator bounds that result to ±1,024, applies the activation and then applies the threshold. It also bounds sensory signals to ±1,024 and maps NaN sensory values to zero. Feed-forward accumulation uses the ordinary float sum and retries in double precision after overflow. Recurrent accumulation uses double precision.

Learning uses the same local derivative for each computed neuron. Linear contributes 1, ReLU contributes 1 on its positive side and 0 elsewhere, and tanh contributes `1 - activation²`. The derivative also includes sensitivity and activity. A closed threshold or saturated preactivation blocks local credit. For tanh, floating-point saturation produces an activation of ±1 and a zero derivative. [Activation setup](../../src/neurals/fun/activation.c) · [Evaluator](../../src/neurals/fun/evaluate.c) · [Learning](../../src/neurals/fun/learning.c)

### Recurrent connections and neuron memory

One call to `neural_evaluate` advances one tick. `neural_action_probabilities` also advances a tick through that evaluator. Immediate edges read the current tick and delayed edges read a snapshot of the preceding tick, including any previous sensory signals. Set a delayed edge by OR-ing `neural_delayed_bit` into its source ID when building the graph. Delayed edges can close cycles or connect a neuron to itself. DOT exports show those edges as dashed lines.

Supply optional neuron settings to `spawn_neural_brain_with_memory`, sorted by neuron ID. A computed neuron's previous activation contributes `persistence * previous_activation` to its weighted sum. Persistence of 1 retains a signal in the absence of new input. Values below 1 decay by that fraction each tick, and zero disables retention. A threshold clears a computed activation whose magnitude falls below it. The caller continues to supply sensory signals directly. Each tick is a single ordered evaluation with one snapshot, so a cycle can carry a signal into another tick while keeping it bounded.

The builder assigns one snapshot slot per delayed source or persistent neuron, shared when a neuron serves both roles. A neuron with only a threshold requires no snapshot slot. Feed-forward graphs with default activation require no extra arrays. The brain owns the slots by stable ID and each cluster has its own range of neuron IDs. `neural_reset_state` clears the state of a brain, cluster or individual entity. `neural_reset_neuron` also addresses a packed neuron by ID. Resets clear live signals and matching snapshot values. They preserve learned weights, and callers can clear eligibility traces separately for a new task. [Memory setup](../../src/neurals/ins/memory.c) · [State reset](../../src/neurals/fun/reset.c)

### Neural regulation

Build optional modulatory connections with `spawn_neural_brain_with_modulation`. A connection names a source neuron ID, a property, a signed weight and a target. Use a stable neuron ID for an individual or packed neuron. For a cluster, use its first neuron ID with `neural_mod_cluster_bit`. Cluster properties apply to each packed neuron in the range, and each neuron can also receive its own modulators. Input signals are supplied by the caller and can act as sources. The DOT exporter draws modulatory connections as dotted lines.

Modulators always read the previous-tick snapshot, regardless of the source and target's order. Each contributes `previous_source_signal * weight` to its property. Contributions sum in a fixed order. Cluster and neuron contributions combine before clamping the effective property. Activation, gradient recording and reward all use the same snapshot for the decision, so a regulator can be recurrent without creating a same-tick feedback loop.

| Property | Baseline and bounds |
|---|---|
| Activation sensitivity | Gain on the incoming weighted sum, with baseline 1 and bounds [0, 4] |
| Excitation and inhibition | Signed offset added to the weighted sum, with baseline 0 and bounds [−1,024, 1,024] |
| Activation threshold | Existing deadband around zero, with bounds [0, 1,024] |
| Persistence and decay | Existing retained fraction of the previous activation, with bounds [0, 1] |
| Activity | Gain on the full activation, including excitation and retained state, with baseline 1 and bounds [0, 1]. Also contributes to attention for a scheduled cluster. |
| Attention | Cluster-only contribution to scheduling demand |
| Learning rate | The existing brain rate or cluster override for incoming plastic edges, with bounds [0, 1] |

The graph stores only the modulation connections and any extra snapshot slots needed for their sources or persistence targets. Temporary values are recomputed from that snapshot and leave baseline settings intact. A zero activity gain silences a cluster, and a zero effective learning rate freezes its affected plastic weights for that reward. The reverse pass uses sensitivity and activity in the activation derivative and treats regulatory snapshot values as constants. Apply a decision's reward before advancing or resetting the snapshot if it should use that decision's modulation. Graphs without modulation keep their existing settings and require no modulation array. [Setup](../../src/neurals/ins/modulation.c) · [Runtime modulation](../../src/neurals/fun/modulation.c)

### Selective attention and cluster scheduling

Call `neural_schedule_cluster` during setup for each cluster that can run on a schedule. The policy supplies baseline attention, sleep, wake and active thresholds, a priority from 0 to 31, and active and reduced evaluation periods in brain ticks. A brain without scheduled clusters evaluates its graph as usual. `neural_set_schedule_budget` limits the number of opted-in clusters that may evaluate each tick. Zero gives those clusters an unlimited budget. Individual neurons and clusters without a schedule still run every tick.

The scheduler adds cluster-targeted attention and activity contributions from the previous-tick modulation snapshot to the policy's baseline, then clamps demand to [0, 1]. Demand at or below the sleep threshold makes the cluster dormant. A dormant cluster wakes at the higher wake threshold and is immediately eligible. Demand at or above the active threshold uses the active period. Other awake clusters use the reduced period. Once a cluster is due it stays eligible until served or until its state or period changes.

The planner visits only scheduled clusters, indexed in the brain's existing ordered children. When demand exceeds the budget, it ranks eligible clusters by priority plus quantized demand and breaks ties in stable neuron ID order. Every fourth tick under contention, one slot rotates through eligible cluster IDs, so a continuously due cluster eventually runs even when stronger signals keep arriving. The planner uses a fixed-size rank histogram. It allocates no buffers during a tick.

Skipping a cluster holds its published activations and freezes its internal memory. Incoming signals are neither accumulated nor replayed. When the cluster next runs, immediate edges see the current tick and delayed edges see the previous snapshot, which includes any held activations. Persistence and decay advance once per cluster evaluation. Consumers can use activity modulation when a held output should be gated off immediately. A skipped cluster records no fresh eligibility and passes no same-tick gradient through its held activations. Prior traces continue to decay and can still receive delayed reward. Resetting a brain or cluster resets its schedule and state while preserving the weights. [Scheduler](../../src/neurals/fun/schedule.c) · [Evaluator](../../src/neurals/fun/evaluate.c) · [Learning](../../src/neurals/fun/learning.c)

### Multi-action decisions and delayed credit

1. Set the input signals and call `neural_action_probabilities` with one caller-owned float per output. Outputs compete in ascending neuron ID order. Softmax subtracts the largest finite score before exponentiating and rejects non-finite scores.
2. Call `neural_sample_action` with those probabilities and a private seed stream. The same weights and seed state produce the same draw. A weight of zero is never sampled.
3. For a learning decision, call `neural_record_action` with the selected action and the probabilities from that evaluation, before evaluating again. It reuses the saved signals and one brain-local gradient buffer. It seeds each output with `(output == action) - probability` and walks the graph backwards, propagating through both fixed and plastic edges.
4. Call `neural_apply_reward` when an outcome arrives. Each plastic edge accumulates `trace = decay * trace + destination_gradient * source_signal` when a decision is recorded. A reward applies `weight += rate * reward * trace`. Gradients and traces are bounded to ±1,024, reward updates clamp trained weights to ±8, and zero or non-finite rewards leave weights unchanged. Rewards leave traces available for later outcomes. Call `neural_clear_traces` at an episode or task boundary.

Select plastic edges during immediate setup with `neural_enable_plasticity`. It takes a sorted list of edge slots local to the brain or destination cluster. Only those slots get an eligibility trace. The first plastic selection reserves the gradient buffer, and graphs with only fixed edges require no learning arrays. A cluster's learning rate overrides the brain rate for edges into that cluster. Rates are in [0, 1] and default to zero on a brain. Decay is in [0, 1), advances per recorded decision and defaults to zero. Weights, traces and scratch belong to each brain. Inference and learning reuse them without allocating. [Decision functions](../../src/neurals/fun/decision.c) · [Credit and reward](../../src/neurals/fun/learning.c) · [Setup](../../src/neurals/ins/learning.c)

For learning on a recurrent graph, a plastic delayed edge uses its saved source activation in the eligibility trace. Backpropagation is limited to the current tick. The previous-tick snapshot is treated as an input, and saturation or a closed threshold stops the local gradient. Eligibility traces still carry prior decisions forward for later reward.

### Structural plasticity

Enable edits on a hybrid brain with `neural_enable_growth`. The caller owns the synchronization point and invokes `neural_edit_brain` after the current evaluation and reward cycle. Calls from a deferred ECS stage are rejected. Packed neurons can be appended to or removed from an existing cluster. Weighted links can be added to or removed from either representation. An edge address uses the destination's stable ID and incoming ordinal. Additions can refer to a delayed source with `neural_delayed_bit`. Removing a packed neuron removes its incident weighted links. Individual inputs, outputs and specialized neurons stay in place. Packed modulation sources and individually targeted regulatory neurons are protected from deletion.

A split adds a unit-weight link into the inserted neuron and keeps the original weight and trace on the link out. A delayed original keeps its delay on the link in. This preserves the linear path when both parts evaluate together. A split across an independently scheduled or modulated cluster can change activation timing or magnitude. The builder stages and validates the edited graph before transferring ownership. Surviving ECS entities, stable IDs, activation settings and signals, retained memory, schedules, learned weights and traces carry forward. Packed IDs are never reused. `neural_stable_signal` reads an editable brain by stable ID. The indexed evaluator retains its compact arrays and makes no heap allocations during inference or learning.

The opt-in policy limits neurons, weighted connections, the interval between additions, and a conservative byte charge for graph-owned payload and transient staging buffers. The byte charge excludes ECS allocator metadata. Activity and performance state is allocated only for opted-in brains. Call `neural_growth_observe` once after a completed decision and reward to sample activation using a byte-sized moving average and to report performance. At most one automatic edit is attempted per configured window. When mean performance stalls below 95%, the brain's own seed stream chooses an active earlier individual source for a new zero-weight plastic link into a cluster. Otherwise the policy can prune a plastic link with low eligibility and either negligible weight or low sampled activity on a weak link. It keeps at least one incoming edge per target and leaves incoming edges on modulatory sources alone. [Edit transaction](../../src/neurals/fun/edit/_.c) · [Growth policy](../../src/neurals/fun/growth.c)

Run `bash bsh/tst.sh all --module neurals` for the isolated suite. `neural_reward` checks the numeric policy update and private weights, and `neural_avoidance` trains twelve seeded policies in a two-lane simulation. `neural_actions` checks stable probabilities and seeded sampling. `neural_credit` checks signed and delayed rewards across clusters and an individual neuron, fixed edges, private weights and allocator calls. `neural_hybrid` compares mixed and individual graphs with hand-calculated signals, checks weight ownership, and counts allocator calls across repeated evaluations. `neural_recurrence` checks mixed cyclic paths, tick order and saturation. `neural_persistence` checks decay, thresholds, independent state and selective resets. `neural_cleanup` checks cascading deletion of recurrent and learning arrays and measures retained heap on glibc. `neural_modulation`, `neural_modulated_memory` and `neural_modulated_reward` check cross-representation targets, competing signals, isolated state, recurrent modulation and temporary learning rates. `neural_cluster_states`, `neural_budget`, `neural_dormant_memory` and `neural_scheduled_learning` cover adaptive cadence, fairness, held state and delayed credit. `neural_edits`, `neural_pruning`, `neural_growth_seed` and `neural_growth_cleanup` cover edit validation, stable IDs, learned and recurrent state, protected regulators and repeated release of staged buffers. [Neural tests](../../src/neurals/tst)

### Population storage and execution

Connection owners keep contiguous source and weight arrays. Sources, packed-cluster incoming ranges, and compiled memory, modulation and activation settings are immutable after construction. During setup, `neural_share_topology` compares each block with a reference brain and lets matching blocks share one reference-counted allocation. The reference brain may be deleted while other brains continue to use its blocks. Weights, traces, previous activations, learning scratch, schedules and structural growth state stay private.

The forward pass collects action outputs as it visits their ECS neurons. `neural_action_probabilities_batch` evaluates a cohort with a common output count into the caller's existing probability buffer and normalizes its contiguous rows. It validates every brain and its output count before advancing any member. A rejected request leaves signals, recurrent snapshots, schedules, growth ticks and the caller’s probability buffer intact. Packed clusters keep adjacent weights and incoming ranges, and a dormant cluster skips the connection lookup and all weighted work. Learning reuses each brain's gradient scratch. Recurrent and plastic state remains optional.

Immediate edge additions and removals inside a packed cluster validate the affected row and replace only that cluster's connection, range and eligibility buffers. Shared buffers stay valid for peers. Delayed edges, node changes, individual connections and splits use the whole-graph transaction because they can change execution slots or snapshots. [Shared storage](../../src/neurals/com/storage.c) · [Cohort setup](../../src/neurals/fun/share.c) · [Batched decisions](../../src/neurals/fun/decision.c) · [Structural edits](../../src/neurals/fun/edit/_.c)

### Evaluation and memory benchmarks

The fixture gives each brain 22 neurons and 54 edges. The hybrid layout packs 16 intermediate neurons into two clusters. Both layouts keep four sensory neurons and two outputs as ECS entities. The following measurements use an optimized Linux x86-64 module build on a Ryzen 9 7940HS. Each run times 100 single-threaded sweeps at each population size. Times are medians of three runs per layout. Heap deltas come from glibc and include live ECS and allocator overhead. Graph payload is 800 bytes per hybrid brain and 888 bytes per all-individual brain, including array headers and component values.

| Brains | Hybrid heap | Individual heap | Hybrid ms/sweep | Individual ms/sweep |
|---:|---:|---:|---:|---:|
| 1,000 | 1.96 MiB | 2.76 MiB | 0.201 | 0.358 |
| 10,000 | 21.08 MiB | 30.75 MiB | 2.691 | 3.946 |

Build and run the benchmark from the repository with the module's headless test binary.

```bash
zox_extra_dflags=-Dzox_tests bash bsh/build.sh --module neurals --headless --release --logs --out neural_bench
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_hybrid
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_individual
```

The learning benchmark uses the same hybrid graph with 18 of its 54 edges marked plastic. Its 340 bytes of learning data per brain include array headers, sparse traces, learning parameters and gradient scratch. The decision sweep includes inference, softmax and sampling. The full sweep also records the action and applies a reward. Both sweeps recorded zero allocator calls. The table reports median sweep times across three optimized Linux x86-64 runs on the Ryzen 9 7940HS, with 100 sweeps per measurement.

| Brains | Live heap delta with learning | Decision ms/sweep | Decision and learning ms/sweep |
|---:|---:|---:|---:|
| 1,000 | 2.36 MiB | 0.314 | 1.052 |
| 10,000 | 25.52 MiB | 4.592 | 11.640 |

```bash
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_learning
```

In `neural_competing`, a three-action policy sees one of three cues. Each cue has a different correct action. Evaluation using the same 900 seeded trials went from 288 correct decisions (32.0%) to 896 (99.6%) after 1,200 training trials with a separate seed. Evaluation trials leave weights unchanged.

The recurrent benchmark uses the same 22-neuron hybrid fixture. It switches three edges to delayed reads and adds persistence and thresholds to two neurons. Four distinct neuron IDs require snapshots. The graph gains 104 bytes per brain, including the two ECS array headers. The table compares three paired runs of the current optimized Linux x86-64 build on the Ryzen 9 7940HS. Each measurement times 100 sweeps, and both layouts made zero allocator calls during evaluation.

| Brains | Feed-forward heap | Recurrent heap | Feed-forward ms/sweep | Recurrent ms/sweep |
|---:|---:|---:|---:|---:|
| 1,000 | 1.96 MiB | 2.09 MiB | 0.234 | 0.320 |
| 10,000 | 21.08 MiB | 22.60 MiB | 3.270 | 4.740 |

```bash
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_recurrent
```

In `neural_delayed_cue`, each episode shows a cue, runs one blank tick, then scores an action while the cue is still absent. After 800 seeded training episodes, the recurrent policy improved from 246/512 to 512/512 correct decisions on matched evaluation trials. The equivalent memoryless policy scored 246/512 after the same training schedule.

The modulation benchmark adds five modulatory connections and one snapshot slot to the 22-neuron recurrent fixture with learning enabled. This adds 112 bytes of graph payload per brain, including the array header. Both layouts use 340 bytes of learning payload. The table gives median thread CPU time over five paired optimized Linux x86-64 runs on the Ryzen 9 7940HS. Each measurement averages 100 sweeps on one logical CPU. Decision sweeps include softmax and sampling. Full sweeps also record the decision and apply a reward. Both paths recorded zero allocator calls.

| Brains | Unregulated heap | Regulated heap | Unregulated decision ms | Regulated decision ms | Unregulated full ms | Regulated full ms |
|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 2.50 MiB | 2.61 MiB | 0.413 | 0.584 | 1.275 | 1.704 |
| 10,000 | 27.05 MiB | 28.35 MiB | 6.316 | 8.387 | 16.064 | 20.103 |

```bash
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_regulation_control
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_modulation
```

In `neural_context`, a brief context signal selects which cluster can respond to an otherwise identical drive signal. By decision time both policies receive the same input values in either context. Both layouts get the same seeded training and evaluation schedule. The regulated policy reaches 478/512 correct decisions after 64 training trials and 507/512 after 512. The unregulated control scores 249/512 and 264/512 at the same checkpoints. Both start at 239/512.

In the seeded selective-attention experiment, the cue changes 251 times across 512 decisions. The adaptive and always-active graphs produce identical action probabilities and both score 506/512 correct. The adaptive graph evaluates just the relevant cluster and skips 49,152 of 99,328 weighted inputs (49.5%) across those decisions. Both graphs use the same modulation on the outputs to gate the irrelevant signal.

The scheduling benchmark uses that graph with 70 neurons, 194 weighted connections and two 32-neuron clusters per brain. Each sweep changes the cue and evaluates every brain. Times are median thread CPU milliseconds per sweep across five paired optimized Linux x86-64 runs on a Ryzen 9 7940HS. Each measurement averages 100 sweeps on one logical CPU. Live heap deltas include allocator and ECS overhead. Both layouts made zero steady-state allocator calls.

| Brains | Always-active heap | Adaptive heap | Always-active CPU ms/sweep | Adaptive CPU ms/sweep | Adaptive weighted inputs skipped/sweep |
|---:|---:|---:|---:|---:|---:|
| 1,000 | 3.55 MiB | 3.69 MiB | 0.932 | 0.630 | 96,000 of 194,000 |
| 10,000 | 37.24 MiB | 39.12 MiB | 11.202 | 9.266 | 960,000 of 1,940,000 |

```bash
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_attention_control
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_attention
```

In `neural_growing_policy`, the correct action initially depends on the first cue. The task then switches to a second cue that the original graph cannot use. Both policies start with five neurons and three edges. The fixed graph scores 260/512 after the switch, even after 512 training decisions. The adaptive policy grows one edge, scores 509/512 after 64 training decisions and reaches 511/512 after 512. The evaluation trials use a held-out seed and do not update weights.

The structural benchmark uses the same five-neuron task graph and applies one connection addition per adaptive brain. The fixed graph keeps three edges and the edited graph uses four. Heap values include ECS and allocator overhead. Times are median thread CPU times across five paired optimized Linux x86-64 runs on a Ryzen 9 7940HS. Each inference measurement averages 100 population sweeps on a single logical CPU. Both layouts made zero allocator calls during inference.

| Brains | Fixed live heap | Adaptive live heap after edit | Fixed CPU ms/sweep | Adaptive CPU ms/sweep | CPU µs per addition |
|---:|---:|---:|---:|---:|---:|
| 1,000 | 1.34 MiB | 1.48 MiB | 0.113 | 0.134 | 3.905 |
| 10,000 | 14.55 MiB | 16.39 MiB | 1.688 | 2.394 | 5.167 |

```bash
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_growth_control
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_growth
```

### Population optimization comparison

`neural_benchmark_population` creates a learning cohort of 22-neuron, 54-edge hybrid brains with recurrence, modulation and 18 plastic edges each. The baseline is commit `31baf0fa1` plus the benchmark fixture, using one decision call per brain. The optimized cohort shares immutable topology blocks and uses batched decisions. Inference includes softmax. Learning is timed separately and includes recording an action and applying reward. A separate five-neuron cohort times adding and removing one immediate packed-cluster edge for each brain.

Each cell reports mean, p95 and p99 thread CPU milliseconds per population sweep. The statistics are medians across three paired release runs on one logical CPU of an AMD Ryzen 9 7940HS, with 100 samples per phase in each run. The heap delta uses glibc and includes ECS and allocator overhead after the benchmark's own work buffers are allocated.

| Brains | Live bytes/brain before → after | Phase | Before mean / p95 / p99 | After mean / p95 / p99 |
|---:|---:|---|---:|---:|
| 100 | 3379 → 2947 | Inference | 0.0534 / 0.0545 / 0.0549 | 0.0383 / 0.0518 / 0.0603 |
| | | Learning | 0.1119 / 0.1132 / 0.1136 | 0.0707 / 0.0854 / 0.1180 |
| | | Add and prune | 0.7189 / 0.8165 / 0.8883 | 0.0281 / 0.0290 / 0.0301 |
| 1,000 | 2741 → 2266 | Inference | 0.5491 / 0.6149 / 0.6258 | 0.3850 / 0.4246 / 0.4503 |
| | | Learning | 1.1237 / 1.2234 / 1.2649 | 0.6960 / 0.7795 / 0.8113 |
| | | Add and prune | 7.3833 / 8.0391 / 8.7321 | 0.3037 / 0.3270 / 0.3365 |
| 10,000 | 2972 → 2472 | Inference | 7.9803 / 16.2123 / 21.4211 | 5.5618 / 6.4054 / 18.4471 |
| | | Learning | 13.0242 / 16.9203 / 19.1296 | 8.8726 / 10.5302 / 15.7313 |
| | | Add and prune | 77.0164 / 85.5350 / 89.9506 | 3.5797 / 6.3295 / 8.0474 |

Inference and learning reported zero allocator calls in both builds. At 10,000 brains the median retained heap change after 100 add/prune sweeps was 304 bytes in the optimized build. The cleanup tests also exercised repeated creation and destruction of shared cohorts and repeated structural edits. The 100-brain inference and learning p99 values rose by about 0.005 ms even though their means fell.

Seeded scores matched in both builds. Competing actions reached 896/900. Recurrent memory reached 512/512 while the memoryless control stayed at 246/512. Contextual modulation reached 507/512 while its control reached 264/512. Selective attention stayed at 506/512 in both modes while skipping 49.5% of weighted inputs. Structural growth reached 511/512 while the fixed topology stayed at 260/512. `neural_shared_buffers` checks that sharing preserves probabilities, learning remains private, edits detach their affected topology and deleting a reference brain leaves peers usable.

```bash
bin/neural_bench/neural_bench.bin --headless --background --nosaves --tst neural_benchmark_population
```

### ECS and module audit

The module imports its components and tests. Evaluation, learning, scheduling and edits run through explicit calls from the brain owner, so the module adds no pipeline systems, observers, prefabs or frame merges. The graph builder creates individual neurons and compact clusters as non-fragmenting ordered children of the brain. Their tags identify their ECS roles. Stable neuron IDs and dense execution slots index graph data. The ECS parent relationship owns the entities. The binary brain's `GenomeLink` points to the genome owned by Genetics, and `BrainLink` remains available for brain owners.

The brain owns signals, recurrent snapshots, gradient scratch, scheduling and structural state. A cluster owns its packed ranges, incoming weights and eligibility traces. Bounds and scheduling fields stay in their module-owned policy records. No system queries those fields independently. Immutable ranges, source indices and compiled settings can share reference-counted storage. ECS lifecycle hooks manage those allocations through the core wrappers and keep learned weights private. Graphviz export and fixtures stay in their own directories.

The module entry point now includes the component, construction and runtime aggregators. Structural planning, staging, publication and the local connection edit live beside one another under `fun/edit/`. Staging writes retained eligibility straight to its owning array and prepares gradient scratch once. This removes the temporary edge-slot allocation from whole-graph trace reconstruction. The growth component uses 56 bytes on x86-64, down from 64, by grouping its fields to reduce padding. The generated interface exposes fewer helpers and both file-local edit and sharing macros stay in their implementation. Core, Collections, Genetics and Maths remain the four direct providers.

| Source and ECS metric | Before | After |
|---|---:|---:|
| Production code lines | 2,545 | 2,557 |
| Test code lines | 1,881 | 1,917 |
| C source files | 30 | 37 |
| Generated interface code lines | 484 | 432 |
| Function matches in the module report | 147 | 141 |
| External function matches | 24 | 23 |
| Macros in the module report | 16 | 14 |
| Data components and tags | 21 + 7 | 21 + 7 |
| Systems, observers and prefabs | 0 | 0 |
| Direct dependencies | 4 | 4 |
| Hand-written externs and mutable globals | 0 | 0 |

`bsh/stats/code.sh` counts C source and separates test code. `bsh/stats/module.sh neurals` includes the generated interface and counts functions with its same-line pattern. Its counts are source matches, including inline declarations in the generated interface. `bsh/devops/module_deps.sh --module neurals` reports direct providers, and `--check-isolation neurals` checks the boundary. The existing tools and population fixture cover these measurements.

The new setup regression uses a two-neuron graph to check that construction, scheduling and plasticity setup decline deferred stages and succeed on the immediate world. Temporarily removing the budget guard made the test fail because the queued component appeared after merge. The shared-buffer test also exercises ECS copying and deletion directly. Seeded controls continue to check learning, memory, modulation, attention and growth without a rendered app or game boot.

The runtime comparison uses the unchanged population fixture against `25adaeb80` in three paired Linux x86-64 release runs on one logical Ryzen 9 7940HS CPU. Live heap stayed at 294,720, 2,265,520 and 24,720,608 bytes for 100, 1,000 and 10,000 learning brains respectively, including ECS and allocator overhead. All runs reported zero inference and learning allocations. At 10,000 brains the measured times were:

| CPU ms per population sweep | Before mean / p95 / p99 | After mean / p95 / p99 |
|---|---:|---:|
| Inference | 5.458 / 8.552 / 15.462 | 5.326 / 8.379 / 17.344 |
| Learning | 8.715 / 10.894 / 14.626 | 8.536 / 12.250 / 15.603 |
| Immediate add and prune | 3.653 / 6.168 / 7.949 | 3.732 / 6.541 / 8.381 |

Per-run means overlapped. The median p99 rose in all three phases, so the measured gains are in interface size, component layout and setup safety. The isolated Linux test and production builds and the Windows cross-build passed, as did all 26 correctness tests and the existing benchmark checks.

Callers serialize work on each brain and use immediate setup or structural publication between ticks. Whole-graph edits still allocate staged buffers, while steady-state evaluation and learning reuse entity-owned buffers. Shared immutable blocks still require their module-specific lifecycle hooks, and the generated header includes component types and hook declarations. The audit covers isolated headless builds and keeps gameplay integration with the owning module.

### Activation and validation comparison

`neural_xor` trains the two output connections of matched policies for 4,096 sampled actions with seed 6471 and signed reward. Both policies use the same fixed hidden weights and biases. The control uses linear hidden activations and the other policy uses ReLU. Greedy evaluation covers all four input combinations exactly once.

| Policy | Before training | After training | Correct sampled actions during training |
|---|---:|---:|---:|
| Linear | 2/4 | 3/4 | 2,565/4,096 |
| ReLU | 2/4 | 4/4 | 3,476/4,096 |

The activation regressions check a tanh trace against a finite difference, the binary ReLU gate, ownership through sharing and structural edits, and matching saturation and bias after overflow cancellation in both evaluation paths. The invalid-request regression snapshots signals, previous activations, cluster and brain schedules, growth ticks and caller output before attempting rejected calls. The seeded competing-action and delayed-cue tests still reach 896/900 and 512/512 respectively.

Use `neural_benchmark_population` for the default policy and `neural_benchmark_population_nonlinear` for the same modulated, recurrent fixture with two shared activation settings. The comparison uses three interleaved Linux x86-64 release runs per variant on one logical Ryzen 9 7940HS CPU, with 100 timed sweeps per cohort and a baseline built from `f7c30d828`. The figures show medians across runs. Timed inference and learning counted zero allocations in every run.

| Live glibc heap, bytes | Baseline | Default linear | Two shared activation settings |
|---|---:|---:|---:|
| 100 brains | 294,720 | 294,608 | 299,968 |
| 1,000 brains | 2,265,520 | 2,265,376 | 2,285,120 |
| 10,000 brains | 24,720,608 | 24,720,464 | 24,985,840 |

| CPU ms per 10,000-brain sweep, mean / p95 / p99 | Baseline | Default linear | Two shared activation settings |
|---|---:|---:|---:|
| Inference | 5.283 / 7.039 / 13.170 | 7.048 / 9.440 / 14.431 | 7.377 / 9.344 / 15.376 |
| Learning | 8.554 / 11.879 / 14.558 | 8.957 / 11.213 / 14.933 | 8.967 / 12.312 / 14.780 |
| Immediate add and prune | 3.816 / 5.578 / 7.178 | 3.749 / 6.353 / 8.027 | — |

At 10,000 brains, the mean inference sweep took 33% longer with the up-front validation in the default policy. The nonlinear fixture used about 26.5 more live heap bytes per brain, including ECS and allocator overhead.

Build and run the two current variants from the repository root.

```bash
zox_extra_dflags=-Dzox_tests bash bsh/build.sh --module neurals --headless --release --logs --out neural_activation_bench
(
    cd bin/neural_activation_bench || exit
    for test in neural_benchmark_population neural_benchmark_population_nonlinear; do
        taskset -c 2 ./neural_activation_bench.bin --headless --background --nosaves --tst "$test" || exit
    done
)
```

## What a child inherits

Extend the genetics module’s packed genome storage with founder generation, crossover and mutation. Neurals owns decoding neural genes into an executable graph and evaluating it. The game chooses which NPC kinds breed together, the conditions they encounter and which outcomes matter. This follows Shiffman’s population loop of variation, evaluation, selection and reproduction. [Genetics module](../../src/genetics/_.c) · [Evolutionary Computing](https://natureofcode.com/genetic-algorithms/) · [Neuroevolution](https://natureofcode.com/neuroevolution/)

Use one compact, versioned DNA string with deterministic rules for growing both structures. For example, one body instruction can specify a mirrored pair of legs, their attachment slots, part template and scale. The body builder expands it into left and right parts and assembles them through the existing slot tree. A neural instruction can likewise repeat a small circuit and supply a shared starting weight, with sparse overrides for connections that differ. Changing the leg scale in one place then changes both legs in the offspring. [Body assembly](../features/body_equips.md)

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

1. After realm character kinds exist, seed a founder population per participating kind. Derive random streams from the realm seed, kind, generation and individual slot so spreading work across frames produces the same population. [Realm steps](../../gam/zoxel/sys/_.c) · [Character generation](../../gam/zoxel/characters/sys/characters.c)
2. Run short steering trials on compact population records during realm generation. Decode both the body and brain for each trial. Use the gameplay graph evaluator and learning rule with a cheap ground-plane simulation that uses the decoded body width for obstacle clearance. Give each candidate the same mix of open ground and obstacles. Score arrivals and time spent stuck across trials. Reward updates change an individual's behavior during a trial. Its aggregate fitness affects its chance of breeding.
3. Carry a few survivors forward, select parents in small seeded tournaments within each kind and fill the remaining slots with offspring. Cap population size, generations, trial steps and graph size. Keep the step's work tag until the final cohort is ready.
4. Keep the resulting individuals under stable realm IDs. The region's existing population map determines spawn density. When a Smart spawn is due, claim an available individual of the selected kind for its home and retain that assignment across streaming. Save the roster, DNA and individual learned changes so continuing a realm restores its population. [Region population](../../src/npcs/sys/population.c)

## Give each Smart NPC a brain

Introduce the `Smart` tag on participating NPCs. When a Smart NPC is instantiated, create a private `Brain`, parent it to the NPC and point the NPC's existing single-target `BrainLink` relation at it. Make setup idempotent so reactivation retains learned weights. Despawning the NPC releases the brain and its neurons, clusters and connection arrays. Publish the link once the graph is ready.

Decode the individual's DNA into the hybrid layout and apply its saved lifetime weight changes by gene ID. Gameplay supplies distinct values per input and keeps weights across decisions. [Neurals module](../../src/neurals/_.c)

## Learn from movement in play

At a fixed simulation interval, read the AI's movement request, target offset in the character's ground plane, and whether the way ahead is blocked. Evaluate the decoded graph in dependency order. For the first experiment, let the outputs score idle, forward, back, left and right. Sample an action from those scores and map it to a bounded world-space stick direction. Write that to `characters3.MoveDirection` and its heading to `characters3.FaceDirection`. Clear both when the target disappears, movement is disabled or the character reaches `MoveToBuffer`.

After the motor and physics have acted, reward progress toward the same target and penalize pushing into an obstacle. Count arrival once. If the target changes, discard the unfinished sample. For example, a villager that tries a sidestep around a wall can earn credit when the next steps bring it closer to home.

Use the shared multi-action policy and eligibility traces. Apply outcomes from previous movement before recording the next decision, and clear traces when the task changes. Deliver the arrival reward before clearing the trace.

## Proposed ECS components and scheduling

| Owner | Proposed data and existing components to reuse |
|---|---|
| Genetics, persistent individual | `Genome` (byte array), `IndividualId` (stable realm-local integer) and `LearnedWeights` (sparse array of expanded edge IDs and weight deltas for save/stream). Keep the individual under its realm roster when its body streams out. |
| Realm population generation | A generation job per participating kind owns `Generation`, a trial cursor and two bounded cohort buffers. Each candidate has fitness, a genome and its private trial state. Keep these temporary buffers off live characters. |
| NPC | Proposed `Smart` tag and exclusive `IndividualLink`. Reuse `BrainLink`, `MoveDirection` and `FaceDirection`. |
| Neurals, live brain | Reuse `NeuronId`, `Signal` and the input and output tags. The destination owner already holds the compiled edges in `NeuralConnections`. Configure eligibility traces on the owners that learn. Keep pending movement outcomes with the gameplay owner. Give each weight one writer per decision. |

1. A realm-stage observer creates generation jobs once the character kinds are ready. A proposed `population_trial_system` advances a bounded number of trial steps per update. `population_breed_system` consumes a fully scored cohort once, swaps buffers and advances its generation. Publish the final cohort once per kind before advancing the realm stage.
2. A Smart NPC spawn observer resolves `IndividualLink`, decodes the genome, builds the body and publishes `BrainLink` after initialization. Saving or streaming out snapshots the learned deltas while the brain still exists.
3. A proposed `smart_move_input_system` runs after AI goal selection and before `character3_move_system`. At each decision it consumes the previous physics outcome, calls the shared learning and inference functions, and writes character intent. Between decisions it holds intent or clears it immediately if control is lost. Iterate by owner so two workers never update the same brain. Realm trials call the same functions on their own buffers.

## Route the input through characters3

The 3D character prefab already initializes both directions. Player devices write those fields in `player3d_move_system`. Their consumer, `character3_move_system` in controllers3, currently selects only `PlayerCharacter`. Extend its selection to players and Smart NPCs and run the neural input writer before that consumer. The existing motor then applies turning, acceleration and speed limits. [Character prefab](../../src/characters/characters3/pre/character.c) · [Motor registration](../../src/controllers/controllers3/sys/_.c)

For Smart NPCs, exclude the old forward push and target-turn torque so each body receives one movement command. Keep goal selection, upright balance and physics active. The old forward system also requests jumps at steps. Preserve that check using the commanded heading when enabling Smart movement on terrain. Ordinary NPCs continue through their current AI movement path until the later refactor. [NPC forward movement](../../src/ai/sys/move_forward_system.c)

## Speech as a brain output

Give the brain a second set of action outputs for speech. On a conversation turn, the dialogue system offers choices the NPC can ground in its observations. For example, seeing a slime near the gate makes a warning available. Score the available intents, including silence, then bind the chosen intent to a listener and a known subject. Movement can continue while the NPC speaks.

For a first implementation, try this inside an existing conversation. A proposed dialogue branch presents legal acts such as greet, warn or continue the current topic. A chosen warning carries the observed threat and its last known location on the dialogue process. Resolve that message to a short line such as “Watch out! There's a slime by the gate.” Switch branches through `NextNodeLink`. For a line with variable names or places, format the text on the individual process so simultaneous conversations can use the same graph safely. Existing quest branches keep responsibility for checking, giving and handing in quests. [Node processes](../modules/nodes.md) · [Realm dialogue construction](../../gam/zoxel/story/sys/dialogues.c)

DNA can encode starting weights that make a villager likely to warn others. To learn from conversation, associate feedback with the chosen speech act and listener for a short window. For example, a listener acknowledging a warning can reinforce warning in similar circumstances. Use a separate action trace from steering so walking toward the gate does not earn the credit for speaking. Test that a warning requires a perceived threat, silence emits no line, two simultaneous warnings retain their own subjects, and an ordinary quest conversation follows its existing branches.

### When a villager has a quest

Today an NPC receives a realm dialogue tree, and the quest tree already contains its greeting, offer, grant and hand-in paths. For a Smart villager, keep the available quest as a fact and decide **when to bring it up** at a conversation turn. Start by resolving the quest through the NPC’s assigned dialogue root and its `QuestLink`. Check the listener’s quest state before presenting an offer as a candidate. An active quest supplies a progress or hand-in topic instead. [NPC dialogue assignment](../../src/quests/sys/dialogue.c) · [Quest tree](../../gam/zoxel/story/sys/dialogues.c)

Feed the speaker’s affection **toward this listener** into the speech policy alongside quest availability and urgency. A proposed relationship record belongs to the NPC, links to the listener’s persistent identity and holds an `Affection` value. Use a neutral default for strangers. Give an eligible offer a tunable starting bias, then let affection and urgency adjust its score among other available acts. A villager who trusts the player might ask for help immediately. The same villager might only hint at trouble to a stranger, yet ask either listener directly if the danger becomes urgent. Once the player takes up the topic, retain the selected quest on the process so the exchange stays coherent.

When the brain chooses a hint or offer, a dialogue observer builds just that exchange. Parent the generated speech and response nodes to the current process, bind their text to the actual quest, and set the process’s `NextNodeLink` to the first generated node. A hint can let the player ask what happened. An offer gives the player an accept or decline choice. On acceptance, recheck the quest state and invoke the existing give-quest action once. Declining returns to conversation and suppresses that offer for the rest of this conversation. Closing the process releases its temporary nodes. The shared realm tree remains available to other speakers. [Dialogue process](../../src/dialogues/ins/process.c) · [Node lifecycle](../modules/nodes.md)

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
| Target change | Extend `neural_reward` when gameplay supplies targets. Check that a target change discards pending credit. |
| `smart_character_move` | Spawn two Smart NPCs from the same genome. Train one and check independent weights, movement through the motor, and restoration of that individual's weights after streaming and save/load. |

### Integration checks

- Spawn two Smart NPCs and one ordinary NPC. Check that only the Smart NPCs receive brains, training one leaves the other's weights intact, and deleting one removes its neurons and connections.
- Expand a compact fixture twice and compare part attachments, body bounds, neural topology and initial weights. With crossover and learning disabled, follow a seeded lineage over many births. Check that each mutation stays within its per-birth bounds and that inherited changes accumulate.
- Decode and re-encode a fixture DNA string. Cross parents with different hidden nodes and check inherited endpoints, graph bounds and reachability. A child must express its inherited instinct before its first reward.
- Generate the same seed with two generation work budgets. Compare final DNA strings and individual IDs, check for surviving variation, and measure generation time and peak population memory.
- Give identical brains opposite feedback on the same sampled action. Check that its probability moves in opposite directions on plastic edges and fixed weights stay stable. Stream one individual out and back in, then save and reload it. Check its identity and learned weights survive both paths.
- On flat ground, give a Smart NPC a target, observe the predicted direction reach the character motor, and check that the body approaches and clears its input inside the buffer. Remove a target mid-walk and check that the previous command clears. Repeat at a one-block step to cover the jump handoff.
- Run the existing `move_feel`, `npc_speed` and `npc_attacks` tests alongside the new movement case.
