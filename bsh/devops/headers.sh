#!/usr/bin/env bash
# Writes each split module's _.h from its own sources (bsh/devops/header.c, split_modules in bsh/devops/objects.sh).
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
source bsh/devops/objects.sh
# the order first: src/modules.h, from the modules' sources
bash bsh/devops/module_deps.sh --write
tool=obj/header
if [[ ! -x $tool || bsh/devops/header.c -nt $tool ]]; then
    mkdir -p obj
    "${HOST_CC:-cc}" -std=gnu99 -O2 bsh/devops/header.c -o "$tool.$$"
    mv "$tool.$$" "$tool"
fi
# a module's macro calls are expanded with flecs' macros and the headers of the modules before it
lower=(-Iinc/flecs -include flecs.h)
for module in $(split_modules); do
    "$tool" "src/$module" "${lower[@]}"
    lower+=(-include "src/$module/_.h")
done
# each game, a module on top of them all
for game in gam/*/_.c; do
    "$tool" "${game%/_.c}" "${lower[@]}"
done
