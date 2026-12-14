# Skills

A realm's skills are prefabs under the realm (`spawn_realm_skill`, src/skills/ins), a character's are instances of
them (`spawn_user_skill`), in its actionbar or skillbook slots. A skill acts on its `Activate` (the timers: a press
starts its warmup, its end activates it and starts its cooldown). The game's skills are data: gam/zoxel/sys/skills.c.

## Giving one

`/give skill me <skill>` and `/give item me <item> [count]` (src/actions/eve/give.c), in the terminal or from the play
pipe: the realm's skill or item by name (any case, `_` for a space), into the actionbar's first empty slot, else the
skillbook (skills) or the inventory (items, stacked as a pickup's). `tst give_command`.

## Play dead

`PlayDead` (a skill, src/skills/pre/play_dead.c), design in [skills.md](../design/skills.md):

- used, its user starts playing dead: the `PlayingDead` tag (a character's state, non fragmenting); used again, or its
  user wanting to move (`MoveDirection`, a player's input still read while locked), it stops (sys/play_dead.c)
- `PlayingDead` added (eve/play_dead.c): its movement locked (`movement_lock_play_dead`: no walking, turning,
  jumping or balance), turned onto its back, it drops and lies there by its physics; removed: unlocked, turned back up,
  raised by its height over its depth, its balance rights it; its skeleton is limp while it lies (`Limp`, a ragdoll),
  and in XR the player walks off it as its ghost, leashed (doc/modules/physics.md Limp)
- hostile npcs leave it be (ai): a monster seeing it doesn't start or keep a battle with it (`monster_aggro_system`),
  and it's no threat (`npc_threat_position`: no chase, swing or flight); once it stops they attack again. Later: aggro
  falls gradually while it lies there
- tests: `play_dead` (skills), `play_dead_aggro` (ai), `xr_play_dead` (xr)

### Hooking in (a ragdoll, VR's ghost)

`PlayingDead` is the event: observe its add and remove, as the pose's observers do.

```c
zox_on_add(on_ragdoll_begin, [none] skills.PlayingDead);
zox_observer(on_ragdoll_end, EcsOnRemove, [none] skills.PlayingDead);
```

A ragdoll would replace the turned pose (`on_playing_dead`, `on_stopped_playing_dead`): its body limp under physics,
in VR the player's view leaving it as a faint ghost avatar, back in it on the remove.
