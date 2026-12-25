# Engine modules

A top-level module owns one build object and one public header, `<module>/_.h`, its submodules included (transforms'
header has hierarchy, layouts, transforms2 and transforms3). [Transforms source](../../src/transforms/_.c)

## Generated headers

`bash bsh/devops/headers.sh` writes every module's header; every build runs it (desktop, web, android), it takes milliseconds, and an unchanged header keeps its timestamp. Headers are
not in git: edit the module's sources. [Header generator](../../bsh/devops/header.c)

The generator reads the module's `_.c` and the files it includes from inside the module, nothing else, and keeps:

| In the source | In the header |
|---|---|
| `#define`, `#if`.. `#endif`, `#include <system>` | as they are, so one header fits every build config |
| `typedef`, `struct`, `enum` | as they are |
| `static inline` functions, `static const` values | as they are |
| a function | its prototype |
| a global (`__thread` too) | an `extern`, its initializer taken out |
| a `static` function or variable | left out: private to the module (a `static` function the header calls is kept, `static inline`) |
| a macro call at the top (`zoxc_byte(Foo);`) | expanded (flecs' macros and the lower modules' headers), then by these rules, under a `// zoxc_byte(Foo);` line |

A module's sources need nothing for their header. A header has no `#include` of project files: whoever includes it
includes the lower modules' headers first (main.c: `defines.c`, `includes.c`, `_/_.h`, then the modules).

## Module objects

Every module compiles on its own: core, then the modules in the order they use each other (`src/modules.h`, written every
build by `module_deps.sh --write` from the scanner's inferred dependencies; `split_modules` in
[objects.sh](../../bsh/devops/objects.sh)). The build writes each one's unit (`obj/<key>/units/maths.c`): `defines.c`,
`includes.c`, core's header, the headers of the modules before it, then its `_.c`; the
module's own files stay as they are. `main.c` and a module build's universe include only headers. A target links the
modules its units include the headers of (their `.d` files). Module objects are shared by every target with the same
flags (`obj/<key>/`); a target's own unit and link sit in `obj/<key>/<target>/`, and so does a module that reads
`zox_module_universe` or `zox_game`.
Each build marks its cache as used, then clears what's left behind here (`bash bsh/devops/clear_cache.sh --list` shows what
would go): caches and test programs (`tst/bin/tst_<name>/`) no build used for a day, and tests' pictures, sounds, logs and raw
data older than 3 days in `tst/`. What's worth keeping goes in `out/`, which it never touches.

What a module shares has to be public: a `static` function or variable another module uses isn't `static`, and a
`static inline` function using the module's `static` state stays private to it.

Run `bash bsh/tools/test_headers.sh` to check the generator on a probe module: what its header keeps and leaves out,
and a second unit linking against it.

## Verify a module change

Keep engine compilation in the existing Bash build and let the compiler report dependencies. When changing the build,
count both the tools a contributor must install and the project-specific code they must maintain. Header generation
needs a C compiler, nothing else.

Start with [an isolated build and suite](../patterns/modules.md#check-the-boundary). Each module defines
its own component IDs. Other modules see them through generated declarations. Dependency files track
included source and header changes. See [object compilation](../../bsh/devops/objects.sh).

Run `bash bsh/build.sh zoxel --opengl --logs --check-modules` to compile each module entry point independently with the
selected target flags (the units the build writes). Each failure reports its first
compiler error and the command exits unsuccessfully if any module fails. Linking and incremental rebuild behavior
are separate checks.

A new module needs nothing listed: a folder with a `_.c` and its import, the build orders and compiles it.

## Games
A game (`gam/<game>`) is a module on top: its header `gam/<game>/_.h` is generated too, and its unit (`game.c`: every
module's header, then its `_.c`) compiles in the target's folder; `main.c` includes its header (`zox_nexus_game`). A game
uses the engine, the engine never uses a game.

A game's own folder is a sub module when its `_.c` has an import (`gam/zoxel/blocks/_.c`, `import_zoxel_blocks`, named for
the game first: the engine has a `blocks`). Without one it's just a folder its game includes, all a small game needs. Each has:
- its own generated header, and its own unit (`game_blocks.c`) that sees the engine's headers and those of the sub modules
  before it, so one changed builds alone
- a place in `gam/<game>/modules.h` (generated), the order they use each other: two using each other stop the build, as the
  engine's do (`module_deps.sh --game zoxel --module blocks` shows who uses it)
- its tests in its `tst/`: `bash bsh/tst.sh all --module zoxel/blocks` runs them, in the game

The game's import calls the sub modules' (`zox_add_module(zoxel)`), and its `_.c`, on top, uses them all: settings, menus,
and the tests that play it. The engine's own sub modules (`physics/physics3`) have no header or unit of their own yet, their
module's has them.
