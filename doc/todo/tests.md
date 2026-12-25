# Tests
- all test todos go here

- add a rule that flags all > 10 second tests, that are unit tests, flagged
    - > 20 seconds failed
- go through each module, by module, and look at tests
    - do they test design or engine mechanics?
    - are they minimal and asserting useful things?
    - do they cover edge cases deterministically?
- test design: is there a way to include fail inputs too
    - failure run too?
- Micro tests
    - run systems and entities manually when testing systems logic
    - doesnt test phase ordering just smaller ones
    - make a failure case too
- run same runner for all module

## Movement on a fixed clock
These measure movement on the machine's clock, so a busy one can change their numbers: step them by a fixed time
([howto](../howto/tests.md#movement-is-measured-on-a-fixed-clock)). Found 2026-12-25 by reading their checks, none run for it.
- [ ] `walk_view`: the camera's turn and snap in a frame, how far it dips
- [ ] `walk_views`: the head's bob, the stride and the foot's height
- [ ] `physics_turn`: how far its first frame turned, its spin after
- [ ] `punch_wind_up`: the hit within two frames of its mark, the hand's reach
- [ ] `swim`: how fast it sinks, how high it swims up
- [ ] `held_sword`: the hand's reach at the draw's mark
- [ ] `auto_jump`: only how high and far it got, less likely to change

Over 10 seconds:
- [ ] `walk_bob`: 18 seconds on a busy machine, it spawns a player; its bob on a bare skeleton (src/bones/tst/walk_body.c)
