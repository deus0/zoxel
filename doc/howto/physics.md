# Physics

## Movement components

| Component | Type | Meaning |
|---|---|---|
| `DisableMovement` | Tag | Movement systems exclude this entity. It is shared read state, not owned by whichever system changed it last. |
| `MovementLocks` | UShort | Bitmask of the independent reasons movement is disabled. The last reason removed also removes `DisableMovement`. |

Terrain loading, bounds growth, dialogue, sleep and death can hold movement simultaneously. Each has its own reason bit:

| Reason | Owner |
|---|---|
| `movement_lock_chunk` | Waiting for the entity's terrain chunk; terrain linking clears it once linked |
| `movement_lock_bounds` | Waiting for body bounds; bounds growth clears it |
| `movement_lock_dialogue` | Player dialogue; dialogue end clears it |
| `movement_lock_sleep` | Sleeping and the climb on/off; completing the wake motion clears it |
| `movement_lock_fallen` | Off its feet: falling, down or getting up (bones/sys/balance.c); standing again clears it, so does its skeleton going far |
| `movement_lock_dead` | Death; normally cleaned up by entity deletion |

Spawn a body that must wait for both chunk and bounds with `movement_lock_chunk | movement_lock_bounds`. The two systems
then release their own bits independently.

## Changing the components safely

Production writers use the helpers rather than adding or removing `DisableMovement` directly:

```c
movement_lock(world, character, movement_lock_sleep);
// The owning flow ends:
movement_unlock(world, character, movement_lock_sleep);
```

The helpers are idempotent: repeated acquisition by one owner does not add a count, and releasing one owner leaves
`DisableMovement` present until the last reason clears. Fixtures that only construct initial state can still add the
`DisableMovement` tag directly.

Run `bash bsh/tst.sh movement_locks` for interleaved chunk, bounds and sleep ownership. The real `bed_sleep` flow covers
staying disabled while getting off and restoring control after waking. The engine's broader physics rules are in
[physics.md](../modules/physics.md).
