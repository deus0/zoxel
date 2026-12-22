#!/usr/bin/env bash
# Picks a module from a list to type into: its name, folder and doc
#   bash bsh/find/module.sh [word]    word: only the modules whose name or folder has it
#   in a pipe or a script it asks nothing and prints every match, a line each: name, folder, doc (or -)
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/find/pick.sh
word="${1:-}"
modules() {
    grep -rE '^ *zox_module\([a-z0-9_]+\)' src --include=_.c | sort |
        while IFS=: read -r file call; do
            name="${call#*zox_module(}"; name="${name%%)*}"
            folder="${file%/_.c}"; doc="doc/modules/${name}.md"
            [[ -f "${doc}" ]] || doc="-"
            printf '%s\t%s\t%s\n' "${name}" "${folder}" "${doc}"
        done
}
list="$(modules | grep -iF -- "${word}" || true)"
[[ -n "${list}" ]] || { echo "!! no module has [${word}] in its name or folder" >&2; exit 1; }
pick_line module 'head -14 {2}/_.c; ls {2}' <<< "${list}"
