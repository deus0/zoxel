#!/usr/bin/env bash
# Writes each split module's _.h from its own sources (bsh/devops/header.c, split_modules in bsh/devops/objects.sh).
# Skips the work when nothing changed: obj/headers.key line 1 is the key of the sources the headers were made from,
# line 2 the hashes of the headers as written; when both match and every header is on disk there is nothing to do.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
source bsh/devops/objects.sh
source bsh/devops/host.sh
HOST_CC=$(host_cc)
export HOST_CC   # header.c runs its preprocessor
export LC_ALL=C

games() { local game; for game in gam/*/_.c; do basename "${game%/_.c}"; done; }

# a game's folders, its own last: its sub modules in the order they use each other (gam/<game>/modules.h)
game_folders() {
    local module
    for module in $(game_modules "$1"); do printf 'gam/%s/%s\n' "$1" "$module"; done
    printf 'gam/%s\n' "$1"
}

# every header this script writes: one per split module, a game's and one per sub module of it, the modules' order
header_list() {
    local module game folder
    for module in $(split_modules); do printf 'src/%s/_.h\n' "$module"; done
    for game in $(games); do
        for folder in $(game_folders "$game"); do printf '%s/_.h\n' "$folder"; done
        [[ ! -f gam/$game/modules.h ]] || echo "gam/$game/modules.h"
    done
    echo src/modules.h
}

# the key of the sources: every src and gam .c file by name and content, and the scripts that make the headers
sources_key() {
    { find src gam -name '*.c' -type f | sort | xargs -d '\n' sha256sum
      cat bsh/devops/header.c bsh/devops/objects.sh bsh/devops/module_deps.sh bsh/devops/headers.sh
    } | sha256sum
}

# the hashes of the headers on disk, in header_list's order
own_key() { xargs -d '\n' sha256sum < <(header_list) | sha256sum; }

mkdir -p obj
key=$(sources_key)
if [[ -f obj/headers.key ]]; then
    missing=0
    while IFS= read -r header; do [[ -f $header ]] || missing=1; done < <(header_list)
    old_key= old_own=
    { read -r old_key; read -r old_own; } < obj/headers.key || true
    if [[ $missing == 0 && $old_key == "${key%% *}" && $old_own == "$(own_key)" ]]; then
        exit 0
    fi
fi

# the order first: src/modules.h and each game's, from the modules' sources
bash bsh/devops/module_deps.sh --write
for game in $(games); do bash bsh/devops/module_deps.sh --game "$game" --write; done
tool=obj/header${host_exe}
if [[ ! -x $tool || bsh/devops/header.c -nt $tool ]]; then
    "$HOST_CC" -std=gnu99 -O2 bsh/devops/header.c -o "obj/header.$$${host_exe}"
    mv "obj/header.$$${host_exe}" "$tool"
fi
# a module's macro calls are expanded with flecs' macros and the headers of the modules before it
lower=(-Iinc/flecs -include flecs.h)
for module in $(split_modules); do
    "$tool" "src/$module" "${lower[@]}"
    lower+=(-include "src/$module/_.h")
done
# each game, a module on top of them all, its sub modules between
for game in $(games); do
    above=("${lower[@]}")
    for folder in $(game_folders "$game"); do
        "$tool" "$folder" "${above[@]}"
        above+=(-include "$folder/_.h")
    done
done
# the key last, and only once every header is on disk: a temp file moved in place, so two builds in one tree are safe
{ printf '%s\n' "${key%% *}" "$(own_key)"; } > "obj/headers.key.$$"
mv "obj/headers.key.$$" obj/headers.key
