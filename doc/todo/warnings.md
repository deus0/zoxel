# Warnings
Warnings seen in normal game runs, to fix at their cause: a warning's there to warn, it isn't quietened. Fixed items
move to [done.md](done.md), with a line on the cause and the fix.

## Saves
- [ ] `a journal of [character] couldn't be written, it's tried again`, once or twice as most new games start
    - cause: the character's journal is written while items just given to it (the punch skill, a hat, coins, cookies)
      still wait for their save ID, and its slots' `DataLink`s to them can't be written without one
      (`src/saves/fun/tree/write.c`)
    - it's written on a later try
    - to try: the journal waits for its new members' IDs before it's written, as `save_journal_identifying`
      (`src/saves/fun/journal.c`) already checks for one being unloaded

## Children lists
- [ ] `Exceeded Capacity`: a fixed size list of children, those past its size are left out. Loop the children query
  instead: `zox_each_child`, or `zox_children` to stop early (`src/_/flecs/mcr/entity_interface.c`)
    - done: map markers, towns, homes, dungeons, chest contents
    - left: 113 calls of `zox_get_children`, `zox_get_children_by_id` and `zox_get_children_by_id_recursive` in game code,
      most in `src/controllers`, `src/ui` and `src/huds`

## Not looked into yet
- [ ] `App has no Canvas in RenderSettings`, once a run in tests
- [ ] `Character [character] Missing Hand`, at times as a saved game is continued (`src/actions/sys/hold.c`)
