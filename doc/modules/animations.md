# Animations

Moves values on entities over time: fades, position lerps, float tweens, shakes, oscillations and sequences of animation states. Tween curves (dat/ease.c) and the state values (dat/animation_states.c) are data; the systems write other modules' components: rendering's Alpha, transforms' position, scale and rotation.

## Components
| Name | Holds |
|---|---|
| `Idling`, `OscillatePosition3D` | tags: filters for idle_system and oscillate_system |
| `OscillateStartPosition3D`, `OscillateDeltaPosition3D` | float3: an oscillation's base position and per-axis amplitude |
| `AnimationState` | byte: which animation it is (zox_animation_* values) |
| `AnimationStart`, `AnimationDelay`, `AnimationLength` | double: when it started, its delay, its length |
| `EternalRotation` | float4: a quaternion turned forever by eternal_rotation_system |
| `AnimateSourceFloat`, `AnimateTargetFloat` | float: animate_alpha_system's endpoints |
| `FadeOutTime` | float: a fade's length |
| `AnimationIndex` | byte: the current step of a sequence |
| `AnimationSequence`, `AnimationTimes`, `AnimationTargets`, `AnimationLinks` | arrays: a sequence's states, their lengths, their target values, linked entities |
| `AnimationPositionStart`, `AnimationPositionEnd` | float3: a position lerp's endpoints |
| `LerpToTarget` | entity: the entity a position lerps towards |
| `AnimationTarget`, `AnimationTargetComponent` | entity: a tween's target and the id of its float component |
| `AnimationStartTime`, `AnimationDuration` | double, float: a tween's start and length |
| `AnimationEase` | byte: a tween's curve (zox_ease_*), linear without it |
| `AnimationDeletesTarget`, `AnimationEnded` | tags: the tween deletes its target when done; AnimationEnded marks a finished tween, observe it, it's deleted the frame after |
| `LerpFloatFrom`, `LerpFloatTo` | float: a float tween's endpoints |
| `ShakePosition` | tag: the entity is a position shake |
| `ShakeStrength`, `ShakeOrigin`, `ShakeOffset`, `ShakeLink`, `TweenLink` | float, float3, link: a shake's strength, its target's position without shake, the last offset, and links from a target to its active shake and running tweens |

## Systems and events
| System | File | What it does |
|---|---|---|
| `eternal_rotation_system` | sys/eternal_rotation_system.c | turns Rotation3D forever at EternalRotation's speed |
| `shrink_system` | sys/shrink_system.c | scales Scale1 from 1 to 0 over the first second of a shrink state |
| `idle_system` | sys/idle_system.c | pulses Scale1 with a sine while idle |
| `animation_sequence_system` | sys/animation_sequence_system.c | walks AnimationIndex through an AnimationSequence, starting each step |
| `animate_alpha_system` | sys/animate_alpha_system.c | lerps Alpha between its endpoints over the animation |
| `fadeout_system` | sys/fadeout_system.c | smoothsteps Alpha to 0 over FadeOutTime, by a life's own countdown when there is one |
| `oscillate_system` | sys/oscillate_system.c | oscillates LocalPosition3D with a sine around its start position |
| `lerp_to_entity_system` | sys/lerp_to_entity.c | lerps Position3D towards its target entity's position |
| `lerp_to_position_system` | sys/position.c | lerps Position3D between two positions |
| `lerp_float_system` | sys/lerp.c | tweens a target's float component, eased; done it adds AnimationEnded and deletes itself, and its target if AnimationDeletesTarget |
| `shake_position_system` | sys/shake.c | shakes a target's LocalPosition3D with random offsets fading over its duration, restores the origin |

## Functions others use
| Function | Does | Used by |
|---|---|---|
| `lerp_to_entity` (fun/lerp.c) | eases an entity's Position3D towards another's | src/pickups/fun/collision.c |
| `lerp_to_position` (fun/lerp.c) | eases an entity's Position3D between two positions | src/ui/widgets/ins/popup3.c |
| `add_eternal_euler` (fun/eternal.c) | sets EternalRotation from euler angles | src/debug/fun, src/huds/dbg/mirror.c, src/items/dbg |
| `zox_lerp_float`, `zox_lerp_float_ins` (macros in fun/_.c, over ins's spawn_lerp_float_old, spawn_lerp_float) | tween a target's float component | src/controllers, src/huds, src/vodes/beds, src/debug, src/logs, src/sky, src/ui |
| `spawn_shake_position` (ins/_.c) | shakes a target's LocalPosition3D, refreshing one already active | src/combat/eve/hit.c |

## Tests
| Test | Checks |
|---|---|
| easing_curves | every curve maps t 0 to 1 to 0 to 1, their middle values, the back overshoots and dips, none leaves 0 to 1 when it should not |
| tween_end | a tween ends once with its final value to observers, then is removed; also a zero-duration tween and one whose target is already gone |
| tween_curves | float tweens sample each curve, including both back overshoots and clamped endpoints |
| animation_alpha | delayed alpha lerps and smooth fades hold their endpoints outside the active window |
| animation_shake | shaking follows external moves, refreshes in place, and cleans up its links |
| tween_replace | a new tween of a target's float ends one still running on it, the quick one's value wins |
| lerp_gone | an entity drawn to another stays where it is once that target is deleted |
