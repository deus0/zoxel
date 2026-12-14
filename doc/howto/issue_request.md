# Issues

How to report a bug or ask for a feature. Search the open issues and [todo/bugs.md](../todo/bugs.md) first: if it's
there, add what you saw to it rather than opening another.

## A bug

Title: what goes wrong, where. `Placing a block on a bed's edge does nothing`

Include:
- **What happened**, and **what you expected**
- **Steps** to make it happen, from starting the game; how often it happens (always, 1 in 5)
- **Where:** the platform (Linux, Windows, Android, Quest), the renderer (Vulkan or OpenGL), the game (zoxel), and
  the commit (`git log --oneline -1`) or release
- **Logs:** a debug build (`make rund`) prints them; paste the lines around the error, not the whole log
- **A screenshot or clip** for anything you can see
- A crash: the backtrace (`make gdb`, then `bt`)
- A test that shows it, if you can write one ([tests.md](tests.md)): the quickest way to get it fixed

## A feature

Title: what you want to be able to do. `Pot plants in homes`

Include:
- **What** it is, from a player's side: what you see and do
- **Why:** what it adds to the game, or the problem it solves
- **How it fits:** the design doc it belongs in ([design](../design)), and anything it changes there
- Ideas for how it could work are welcome, but the maintainer decides the design; bigger ones go in a plan
  ([plans](../plans)) before work starts

## After

- Answer questions on it; an issue with no steps to reproduce may be closed until there are
- Want to fix it yourself? Say so on the issue, then see [pull_request.md](pull_request.md)
