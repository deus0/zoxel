# Modules loaded while it runs
Proposal, 2026-12-26. Change a game's module, only it builds, and the running program takes the new one with its world still
open. For desktop debug builds only: releases, web and phones stay one program.

## Where it starts from
- A game's sub modules each have a header, a unit and an import ([modules.md](../engine/modules.md)), so one can be a library
  file (`.so`, `.dll`) of its own
- A game uses the engine and never the other way round, so taking one out leaves nothing calling into it
- Each game will be a git project of its own (2026-12-26). It keeps everything of its own in `gam/<game>/`: code, tests, res
  and docs. The engine builds whichever is there

## What can be swapped
- **What functions do** (systems, spawns, events): the systems and observers of the module are pointed at the new functions.
  The world goes on. Most changes are these
- **What a module holds** (a component's fields, one added or gone): flecs can't take a component out, and what is stored has
  the old shape. The world is restarted, by the program itself, back into the same save
- The loader has to tell the two apart: a hash of the module's components as its header has them

## Steps, each with its test
1. One module of a game built as a library and loaded at boot in place of the linked one, the game's tests the same
2. Loaded again while it runs: a test module's system adds 1, its new build adds 2, the world and its entities kept
3. Changed components are seen and refused, then the world restarted into its save
4. The build watches the sources and loads what it built, a line in the log for each
5. The editor lists the modules, with load and unload

## To watch
- A function pointer kept anywhere but in flecs still points at the old code: the old library stays open, or those are found
- `static` state in a module starts again with it. State belongs in components
- Windows can't overwrite a library in use: each build has its own name
- The engine's functions have to be seen by the library (`-rdynamic`, an export list on windows)
- Tests run by themselves gain little, each starts fresh. Smaller units help those more
