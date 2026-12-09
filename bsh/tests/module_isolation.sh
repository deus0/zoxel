#!/usr/bin/env bash
# Exercise the same graph generator used by build.sh, with small source fixtures.
set -euo pipefail
wrapper=$(realpath bsh/devops/module_deps.sh)
implementation=$(realpath bsh/devops/module_graph.c)
fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT
cd "$fixture"
mkdir -p src/{_,trees,layout} bsh/devops
cp "$wrapper" bsh/devops/module_deps.sh
cp "$implementation" bsh/devops/module_graph.c
printf '%s\n' '_' 'trees _' 'layout _' > bsh/devops/module_dependencies.txt
echo 'int core_count = 0;' > src/_/_.c
cat > src/trees/_.c <<'SRC'
void import_trees(ecs* world) {}
int tree_height(void) { return 1; }
SRC
echo 'void import_layout(ecs* world) {}' > src/layout/_.c
cat > src/modules.c <<'SRC'
#include "trees/_.c"
#include "layout/_.c"
void import_all(ecs* world) {
    zox_add_module(core);
    zox_add_module(trees);
    zox_add_module(layout);
}
SRC
bash bsh/devops/module_deps.sh --universe layout > universe.h
if grep -q trees universe.h; then exit 1; fi
cat > src/layout/app.c <<'SRC'
#ifndef zox_module_universe
int app_height(void) { return tree_height(); }
#endif
SRC
bash bsh/devops/module_deps.sh --universe layout > universe.h
cat > src/layout/local.c <<'SRC'
int local_height(void) {
    int tree_height = 0;
    return tree_height;
}
int external_height(void) { return 1; }
SRC
bash bsh/devops/module_deps.sh --universe layout > universe.h
cat > src/layout/query.h <<'SRC'
// extern int tree_height(void);
extern int core_count;
int height(void) { return tree_height(); }
SRC
echo '#include "../layout/query.h"' >> src/trees/_.c
if bash bsh/devops/module_deps.sh --universe layout > universe.h 2> violations; then
    echo "Expected isolation violations" >&2
    exit 1
fi
grep -F 'src/layout/query.h:2: manual cross-module extern core_count (layout -> _)' violations
grep -F 'src/layout/query.h:3: undeclared dependency layout -> trees (symbol tree_height)' violations
grep -F 'src/trees/_.c:3: circular dependency layout -> trees -> layout (../layout/query.h)' violations
