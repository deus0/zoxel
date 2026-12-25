# Blocks

# Procedural Animation

Animation in Zoxel should make characters feel like physical creatures moving through a living world. Their movements should respond to their momentum, balance, surroundings, actions and interactions with other bodies.

The design takes inspiration from David Rosen's GDC 2014 talk, [Animation Bootcamp: An Indie Approach to Procedural Animation](https://www.youtube.com/watch?v=LNidsMesxSE), which demonstrates the approach used in Overgrowth.

## The central idea

Animation should describe what a character's body is doing, not simply play a sequence because an input or gameplay event occurred.

A character should accelerate into a run, shift its weight when turning, plant its feet on uneven ground, absorb a landing, and react to impacts. These movements should emerge from the character's actual physical state.

The character's animation and physics should influence each other:

```text
       Character intent
       (move, turn, jump)
              |
              v
       Physical movement
       (velocity, forces,
        gravity, contacts)
              |
              v
       Procedural animation
       (gait, balance, pose,
        anticipation, IK)
              |
              v
       Physical skeleton
       (muscles, joints,
        contacts, inertia)
              |
              +----------+
              |          |
              v          |
        Final body pose  |
              |          |
              +----------+
                 feedback
```

Animation and physics form a continuous relationship. Physics provides the movement and forces that animation responds to, while animation provides the desired body pose that physical muscles and joints attempt to follow.

## Design principles

### Movement comes from physical state

Characters should animate according to what their bodies are actually doing.

- Walking and running respond to ground movement, not just controller input.
- Acceleration and deceleration produce weight shifts.
- Turning produces a lean and appropriate foot placement.
- External forces influence the animation naturally.
- Characters can be pushed, knocked off balance, stumble and recover.
- Airborne characters respond to gravity and their momentum.

A character pushed forward should begin moving its legs to recover its footing, even when the player is not providing movement input.

### Procedural movement

A small set of authored poses and movement shapes should provide the foundation. Procedural systems interpolate, adapt and combine them to produce continuous movement.

Movement should not depend on a large collection of fixed animations for every possible situation.

Procedural animation should account for:

- Movement speed and direction.
- Acceleration and turning.
- Limb length and joint limits.
- Ground height and surface angle.
- Body proportions and skeleton structure.
- Current physical forces and contacts.

### Weight and momentum

Movement should communicate the mass of the character.

- Starting a movement has anticipation.
- Stopping has a natural settling motion.
- Turning shifts weight toward the turn.
- Jumping includes a crouch and push-off.
- Landing absorbs force through the legs and body.
- Attacks have wind-up, impact and follow-through.
- Heavy impacts can produce stagger, loss of balance or a fall.

Secondary movement should continue after the main movement stops, rather than every body part stopping at once.

### The world affects the pose

Characters should adapt their bodies to the environment.

- Feet find the ground on slopes and stairs.
- Hips adjust to uneven foot placement.
- Hands can reach for walls, ledges, doors and objects.
- Bodies respond to collisions and obstacles.
- Characters can brace themselves against surfaces.
- Balance and recovery depend on available support.

Environmental interaction should be part of the movement itself, not a separate animation that ignores the world.

### Continuous movement and control

Movement should remain responsive to player input.

Procedural motion must not introduce unnecessary delays or override the player's intended movement. Anticipation, follow-through and physical reactions should improve the feeling of control rather than make characters feel unresponsive.

## Animation layers

Different sources of movement should combine rather than compete for control of the skeleton.

```text
              Final character pose
                      ^
                      |
              Pose composition
                      ^
          +-----------+-----------+
          |           |           |
       Locomotion   Actions    Reactions
          |           |           |
       Walk/run    Attacks     Impacts
       Turning     Casting     Stagger
       Balance     Interaction Recovery
          |           |           |
          +-----------+-----------+
                      |
                Secondary motion
                      |
             Breathing, inertia,
             settling, small shifts
```

The main layers are:

| Layer | Purpose |
|---|---|
| Locomotion | Walking, running, crouching, jumping and turning |
| Actions | Attacks, casting, holding objects and interacting |
| Reactions | Hits, knockback, stumbling, falling and recovery |
| Environmental | Foot placement, reaching, bracing and climbing |
| Secondary | Breathing, weight shifts, inertia and follow-through |
| Look direction | Head, spine and body orientation toward targets |

Layers should blend according to their influence and priority. For example, a character can continue walking while raising a guard, looking at a target and reacting to a hit.

## Locomotion

Walking and running should be driven by actual distance travelled.

A stride should advance according to the character's ground movement. This avoids the feet moving at a fixed animation speed while the body moves at another speed.

The gait should adapt to the character:

- Walking and running have different stride lengths and body poses.
- Faster movement produces longer strides and greater forward lean.
- Acceleration changes the gait naturally.
- Turning can change individual foot placement.
- Stopping allows the current step to finish and the body to settle.
- Slopes and stairs affect foot placement and hip height.

Characters should not need a separate hand-authored animation for every speed or direction.

## Physical bodies and active animation

The physical skeleton should make the character feel present in the world.

Muscles guide the skeleton toward its intended pose, while joints, mass, inertia and collisions determine how the body actually responds.

This allows characters to:

- Absorb impacts rather than play a fixed hit animation.
- Lose balance when pushed hard enough.
- Catch themselves with their hands.
- Fall with physically connected limbs.
- Become limp when unconscious or dead.
- Recover from a fall when physically capable.

The desired pose and the physical pose are not necessarily identical. The difference between them is part of the character's movement.

A strong character might resist an impact and recover quickly. A weak or injured character might stagger or fall.

## Character diversity

The animation design should support different kinds of creatures without assuming every character is humanoid.

Examples include:

- Humanoids with two legs and two arms.
- Quadrupeds with four supporting limbs.
- Small creatures with short, rapid movement.
- Large creatures with heavy, slower movement.
- Slimes and boneless creatures.
- Flying creatures with wings.
- Unusual creatures with extra limbs or different body structures.

The movement should emerge from each creature's skeleton, proportions, joints and movement style. A creature's anatomy should influence how it walks, turns, balances and interacts with the world.

## Simulation detail

Animation and physical simulation should scale with distance.

Nearby characters can have detailed movement, foot placement, physical skeletons and reactions. More distant characters can use simpler procedural movement and reduced physical simulation.

The character should transition between these levels without visible jumps in its pose or movement.

## Intended result

Characters should feel like living physical bodies rather than animated models.

A character should be able to move through the world, react to its surroundings, interact with objects, lose balance, recover, and express its physical condition through movement.

The goal is a unified animation approach where procedural movement, skeletal posing and physical simulation work together.

## Inspiration

- David Rosen, [Animation Bootcamp: An Indie Approach to Procedural Animation](https://www.youtube.com/watch?v=LNidsMesxSE), GDC 2014.
- Overgrowth: physics-driven character movement, procedural locomotion, foot placement and physical reactions.
- Existing Zoxel design: [Physics](physics.md).
- Existing implementation reference: [Bones and Animation](../modules/bones.md).


### Variable skeletal structures

Characters can have widely different skeletal structures depending on their generated voxel bodies. Bone count, arrangement, proportions, hierarchy and joint placement should not be restricted to a standard humanoid skeleton.

The animation system should support a broad range of skeletal structures and adapt its procedural movement to the bones and joints available. This allows generated creatures to have unusual anatomies while still benefiting from procedural animation and physics-driven movement.
