# Pull requests

How to send a change to Zoxel. New here? Read [onboarding.md](onboarding.md) first.

## Before you start

- Pick a task from [todo/current.md](../todo/current.md), [todo/bugs.md](../todo/bugs.md) or an open issue, and say on it
  that you're taking it, so two people don't do the same work
- Bigger or design changes: open an issue first ([issue_request.md](issue_request.md)) and agree the approach
- Changes to core (`src/_`: components every module uses, a node's lifecycle, the phases) need the maintainer's
  agreement before you write them

## Writing it

- C (gnu99) and shell only, no new dependencies
- Small: short functions, few macros, less code. Lean on flecs: components, tags, observers over new systems
- Game content is data: a game (gam/) adds data and rules, general logic goes in an engine module (src/)
- No hard-coded content: colours and tables come from the realm's data and the theme
- Don't remove code that's unused or in progress, only duplicates
- Comments say what and why, in plain words; [patterns](../patterns/_.md) has an example of each kind of code

## Tests

- A change that fixes or adds behaviour comes with a test ([tests.md](tests.md)): `bash bsh/tst.sh <name>`
- An engine feature is tested in its module, on small fixtures (its own blocks, models), never the game's data
- Tests check state, not time: wait for a state to be reached, not a number of frames or seconds
- Before you send it: your test, the tests near your change, and the build:
  ```bash
  bash bsh/build.sh zoxel --logs
  bash bsh/tst.sh <your test>
  ```
- Rendering changes: check both backends (`--vulkan`) and attach a screenshot

## Commits

- A short subject saying what changed, with no colon: `one xr game window open at a time`
- Details as `-` bullets in the body, each one line and one description, a second detail is its own bullet
- No colons, commas or semicolons in the subject or a bullet
- Lower case, and nothing about who or what wrote it (no tool or branch names)
- Linear history, a branch lands by rebase or cherry-pick and never by a merge commit
- One commit per task where you can; squash fixups before sending
- Update the docs your change touches in the same pull request: [design](../design) (what a feature is),
  [engine](../engine) and [modules](../modules) (how it works), and move its line in [todo](../todo) to done.md

## Sending it

1. Fork, branch from `master`, push your branch
2. Open the pull request: what it does and why, how you tested it (the test names), screenshots for anything you
   can see, and the issue it closes (`Closes #12`)
3. CI builds and runs every module's tests in isolation (.github/workflows/build.yml): fix what it reports
4. Review: answer each comment with a change or a reason; push fixes as new commits, they're squashed on merge

## Checklist

- [ ] builds without new warnings
- [ ] a test for the change, passing; tests near it passing
- [ ] no hard-coded content, no game data in engine tests
- [ ] docs updated, todo line moved to done.md
- [ ] short commit subjects
