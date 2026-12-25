# Modules loaded while it runs
Steps 1 and 2 agreed 2026-12-26 ([todo](../todo/engine.md)), the rest a proposal.

Change a module, only it builds, and the running program takes the new one with its world still
open. The goal: every module but core (`src/_`) can be loaded again, so a change in one is tried in seconds. For desktop debug
builds only: releases, web and phones stay one program.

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
5. A test asked of the running program by name, on a world it keeps: load the module, run its test, no boot in between
6. The engine's modules, from the top of `src/modules.h` down: one is loaded again with those that use it, in their order
   (they hold its functions' addresses and its inline ones). Core stays: it has flecs, the world and the loader
7. Later, less of a priority (2026-12-26): the editor lists the modules, with load and unload, and swaps the game it has open

## To watch
- A function pointer kept anywhere but in flecs still points at the old code: the old library stays open, or those are found
- `static` state in a module starts again with it. State belongs in components
- Windows can't overwrite a library in use: each build has its own name
- The engine's functions have to be seen by the library (`-rdynamic`, an export list on windows)
- A test on a kept world can pass on what the one before left: a full, fresh run still decides before a commit
- The lower a module, the more is loaded again with it: colors or maths is most of the engine, no better than a restart
