# Characters
Characters, bodies, physics, combat: features to do, by module. The near queue is in [next.md](next.md).

## Characters and Npcs
- Npcs in towns wear random hats (a third none), hats generated per realm with node graphs
- More variation in town humanoids; female humanoids
- Shirts and shorts look too samey: an art pass, more distinct silhouettes, trims and patterns, adding blueprint
  model nodes if the current boxes, bevels and paint can't make them
- Patrol paths and routines for npcs (by the time of day)
- A sphere collider under npcs that detects nearby characters: spawns and removes their name labels and markers
- Noticing (post mvp, close by is fine for now): npcs notice you by hearing your footsteps (louder running, nearer)
  or seeing you in a vision cone (in front, in range, not behind walls); their glance (ai/sys/glance.c) and turning
  come after noticing
- Boneless npcs (slimes, critters) turn their body to a player they notice (rotate_towards), steadily:
  rotate_towards' PD is underdamped (kP 4, kD 0.5), measure the overshoot first; a tumble or hop fights
  stay_upright_system
- Npcs remember where they were and walk back home: a despawned npc returns at its home now (NpcHome, its seed),
  it should come back where it was and path home. Needs pathfinding (doc/plans/pathfinding.md):
	- pathing octrees: walkable space from the voxel octrees, coarse nodes for long paths
	- A* over them, npcs follow the path; wandering and returning home use it
- Adding or removing a body part: its item slots go with it, the body ui refreshes, the pose stays (the camera and
  head where they were)
- Detachable body parts: a "detachable" line in the tooltip, a slightly different frame colour
- Npc drops: one item picked at random by rarity, from its body parts and inventory, not everything; player
  characters still drop everything, for a chance to pick it back up
- Monster spawn zones per kind, none round towns; npcs spawned from spawn maps in tunks
- Npc labels spawned and removed as npcs come near the player
- Npcs being baited by the player keep running round them, or run away
- Some npcs attack you on sight
- An AOE skill npcs use at low health, with particles
- Npcs' skill range: their raycast range from their skill's range, ActiveAction on npcs (active_action_range_system) (queued: npc-skill-range)
- A death event for characters: xp to the killer, a sound: the xp is there (stats/sys/experience.c), its sound and the event left
- Player death: the camera taken off in the death state: it rides the dead head now (controllers3/sys/head_camera.c has no Dead check)
- A debug view of an npc's voxel positions (porcupine style)

## Bodies and Animations
- Crouch polish (doc/modules/bones.md, tst crouch, bash bsh/tools/walk.sh)
	- the upper body leans a little ahead crouched (the spine's lean is XR's now and owns the root's place: share it)
	- a smaller collision body crouched (Bounds3D lower, stand up only with room above), to fit under low gaps
	- crouched you don't walk off a ledge (stop at the edge, as sneaking does)
	- first person: the camera takes part of the walk's head bob (3.5cm on a 1m body), a setting for it
- Feel like a AAA game: weight, readable motion, the body reacting to the world (each with a gif test, tst walk_views)
	- starts and stops: a lean into the first step, a settle when stopping, not the walk's blend alone
	- turning: turn in place stepping (the feet planted past an angle), lean into turns walking and running
	- running: its own gait (longer strides, lean ahead, arms bent 90 pumping), not the walk sped up
	- feet on slopes and stairs: each foot's ik to the ground under it, the hips down to the lower foot
	- landing: a squash on the knees by the fall's speed, a stumble past a height; a jump's crouch before it
	- hit reactions: the body flinches from where it was hit (an additive turn of the spine and head, eased off), a
	  stagger on a heavy hit, hit stop (a few frames held) on a landed punch for weight
	- anticipation and follow through on every swing: the body winds up, overshoots, settles (dat/swings.c poses)
	- look at: the head and then the spine turn to what the eyes look at (npcs to the player, the player to its aim)
	- hands on the world: a hand on a door it opens, on a wall it walks by close, on a ledge it climbs
	- idles: breathing (the chest's scale), weight shifts, a look around; each character kind its own
	- first person viewmodel: the arms sway with the look's speed (inertia), bob with the steps, a recoil kick
	- the camera: a small shake on hits and landings, a dip on landing, a kick on punching (settings to turn them down)
	- silhouettes readable from far: poses that say what a character's doing (a raised guard, a wind up)
	- additive layers: a breathing, a flinch, an aim on top of the walk, so they mix instead of fighting
	- a swing's speed from the walk's speed and state (WalkSpeed, a byte from the max speed)
	- dropped items in the world bob and turn (a sine)
- Taller characters, up to 3 blocks tall and 2 wide, with bigger doors, for other races
- Limbs' organic shape needs polish, and an art pass on shoulders against shirts (the poking was fixed: tst
  chest_weights)
- Equipment and body uis laid out from the body itself: project each slot's bone into 2D, then place it incrementally at
  the nearest free position without overlapping earlier slots, so a dog or an 8 armed being works too
- Slots on parts, not fixed:
	- slots belong to the item: a chest has a shirt slot, a backpack slot..
	- removing a foot removes its shoe slot, from the ui too; a shoe worn there goes to the inventory, or drops into
	  the world
	- gear comes off freely; parts only from the end of a limb inward
	- tooltips: slot names on body parts and gear; slots that can't be used greyed
	- a body part's tooltip shows its PartLinks and AttachLinks
- An animated ui overlay for the punch
- Switching actions: not while one is active, and a global cooldown after a switch
- Footprints on the ground
- Blueprints: a cylinder shape for fill nodes, used for biceps and forearms; the chest's shape from the old zoxel's
  chest data
- Colour combos: the head a different colour, picked from a lookup table when placing
- Export a character (mesh and bones) to Blender to make animations, and import them back

## Physics and Movement
- Faster flying (check the fly perf tests after: they fly at a set speed)
- Dust particles: jumping, landing, and little puffs walking on dirt
- Raycasts against a character's rotated voxels, as grass does, keeping the bounds as a sweep pass first
- Tumbling: rotational physics from collisions, cubes tip, rock and roll on their own (see doc/modules/physics.md)
	- for cube particles, dropped items, knocked over things, so they land and settle realistically
	- terrain collision pushes out and bounces but never makes spin, Rolling3D only spins like a ball
	- contact point: where the body touches the voxel face (lowest corner / face of the rotated box)
	- push out at an off centre point = torque, spin += (r x impulse) / inertia, as Alpha3D or straight into Omega3D
	- inertia per body: a box's from its Bounds3D and mass (new component, i.e. Inertia3D or Mass), opt in tag (Tumbles3D?)
	- collide the rotated box (its corners), not float4_rotate_bounds' grown AABB, or it bobs as it turns
	- friction at the contact point: sliding turns into rolling, so a sliding cube tips over its front edge
	- rest / sleep: settle flat on a face and stop jittering (helps the character shake bug too, bugs.md)
	- tests, like terrain_collisions: a cube pushed over an edge falls off rotating, a sliding cube tips,
	  a dropped tilted cube lands flat, a resting cube stays still, all at _10fps / _30fps too
- Gravity fields (terrain/gravity, 2026-11-23), more:
	- particles and water flow pulled by the field too, driven top down (from the chunk's field to what's in it, not
	  each particle looking it up) so it scales
	- npcs turning toward a target (ai rotate_towards) and the third person camera along a character's up
	- a test of walking on a wall (sideways gravity, a player's controls: only a ceiling's flip is tested)
	- dropped items, pickups and npcs with TerrainGravity (npcs have it: characters), check they cope
	- a sound for a gravity cube switched on, and its model showing which way it pulls (an arrow, the core's side)
	- terrain faces against a block vox that fills its block (a gravity cube) culled: drawn now, hidden inside it
	- a test that a cube saved switched on flips gravity again once loaded (the load's VoxelNodeDirty rebuilds it)

## Combat, Skills and Stats
- Gear stats in tooltips: i.e. a +5 movement speed item, its stat as a line in its tooltip
- General damage and defence stats (DamageStat, DefenceStat) with Physical and Magical tags; auras and projectiles
  deal magical damage
- Projectiles destroyed when they hit a character (the way pickups are)
- A simple skill tree: hold a skill's unlock button to unlock it, with a screen shake and particles; a new game
  starts with 3 skills, to try each combat style
- Low health: the camera's view shrinks more (a camera property)
- A red screen overlay when you're hit
- Particles: destruction, skeletons dying, bleeding
- Attributes raise base stats as they go up; vitality raises health
- Particles round a character equipping gear (a buff)
- Debuffs scale with their skill's level: a debuff links its Skill, its Damage and Rate scaled by that skill's
  level (the realm's burn and poison are the base, skills/fun/on_hit.c)
- A countdown on screen while waiting to respawn (respawn_time, players/sys/state.c)
- Slime difficulty, after level 1 slimes were made weaker:
	- they're hard to hit
	- curve difficulty by stats, scaled by level too (speed and intelligence are, 2026-11-23)
	- npcs wander at the prefab's speed till their first battle (their speed stat is read as their behaviour changes)
	- the tentacle stops at other characters on its way too (blocks stop it now)
