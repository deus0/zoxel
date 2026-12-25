#!/usr/bin/env bash
# Report source-level module dependencies and generate the unity entry point.
set -euo pipefail
export LC_ALL=C
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd -- "$script_dir/../.."
source bsh/devops/host.sh

usage() {
    cat <<'EOF'
usage: module_deps.sh [-h] [--game GAME] [--list] [--write | --check-isolation MODULE |
                      --universe UNIVERSE] [--module MODULE]

Report source-level module dependencies and generate the unity entry point.

options:
  -h, --help            show this help message and exit
  --game GAME           a game's sub modules (gam/GAME/<module>/), not src's: with --list, --write or --module
  --list                list enrolled source modules, including core as _
  --write               write src/modules.h (a game's: gam/GAME/modules.h), the modules in the order they use each other
  --check-isolation MODULE
                        validate an enrolled module and its closure
  --universe UNIVERSE   generate a standalone module include and import list
  --module MODULE       show dependencies to and from one source module
EOF
}

mode=report
game=
module_filter=
target=
while (( $# )); do
    case $1 in
        -h|--help) usage; exit 0 ;;
        --list)
            [[ $mode == report ]] || { usage >&2; exit 2; }
            mode=list
            ;;
        --write)
            [[ $mode == report ]] || { usage >&2; exit 2; }
            mode=${1#--}
            ;;
        --check-isolation|--universe|--module|--game)
            (( $# >= 2 )) || { usage >&2; exit 2; }
            case $1 in
                --check-isolation)
                    [[ $mode == report ]] || { usage >&2; exit 2; }
                    mode=check-isolation
                    target=$2
                    ;;
                --universe)
                    [[ $mode == report ]] || { usage >&2; exit 2; }
                    mode=universe
                    target=$2
                    ;;
                --module) module_filter=$2 ;;
                --game) game=$2 ;;
            esac
            shift
            ;;
        *) printf 'unknown argument: %s\n' "$1" >&2; usage >&2; exit 2 ;;
    esac
    shift
done
if [[ -n $module_filter && $mode != report ]]; then
    printf '%s\n' '--module needs a source module name and graph report mode' >&2
    exit 2
fi

if [[ -n $game && ( $mode == check-isolation || $mode == universe || ! -f gam/$game/_.c ) ]]; then
    usage >&2
    exit 2
fi
# where the modules are: a folder each, with an import in its _.c
root=src
[[ -z $game ]] || root=gam/$game

temporary=$(mktemp -d)
trap 'rm -rf -- "$temporary"' EXIT

# the scanner, kept built in obj (every build runs --write)
scanner=obj/module_graph${host_exe}
if [[ ! -x $scanner || $script_dir/module_graph.c -nt $scanner ]]; then
    mkdir -p obj
    "$(host_cc)" -std=gnu99 -O2 bsh/devops/module_graph.c -o "obj/module_graph.$$${host_exe}"
    mv "obj/module_graph.$$${host_exe}" "$scanner"
fi

modules=()
declare -A import_names=() import_seen=() known_modules=([_]=_)
for path in "$root"/*/_.c; do
    [[ -f $path ]] || continue
    module=${path#"$root"/}
    module=${module%/_.c}
    [[ $module != _ ]] || continue
    mapfile -t imports < <(sed -nE 's/^void import_([a-zA-Z_][a-zA-Z_0-9]*)[ \t]*\(.*/\1/p' "$path")
    if (( ${#imports[@]} > 1 )); then
        printf 'expected one module import in %s\n' "$path" >&2
        exit 1
    fi
    if (( ${#imports[@]} == 1 )); then
        if [[ -n ${import_seen[${imports[0]}]:-} ]]; then
            printf '%s\n' 'duplicate top-level module import name' >&2
            exit 1
        fi
        import_seen[${imports[0]}]=1
        modules+=("$module")
        known_modules[$module]=1
        import_names[$module]=${imports[0]}
    fi
done
# a small game has none, nor a list
if [[ -n $game && $mode == write && ${#modules[@]} == 0 ]]; then
    [[ ! -f $root/modules.h ]] || unlink "$root/modules.h"
    exit 0
fi
if [[ $mode == list ]]; then
    [[ -n $game ]] || printf '_\n'
    for module in "${modules[@]}"; do printf '%s\n' "$module"; done
    exit 0
fi
if [[ -n $module_filter && -z ${known_modules[$module_filter]:-} ]]; then
    printf '%s\n' '--module needs a source module name and graph report mode' >&2
    exit 2
fi
: > "$temporary/imports"
for module in "${modules[@]}"; do printf '%s\t%s\n' "$module" "${import_names[$module]}" >> "$temporary/imports"; done

scan_files() {
    local isolated=$1 module path
    : > "$temporary/files"
    for module in $([[ -n $game ]] || echo _) "${modules[@]}"; do
        if (( isolated )); then
            paths=$(find "$root/$module" -type f \( -name '*.c' -o -name '*.h' \) -print | sort)
        else
            paths=$(find "$root/$module" -type f -name '*.c' -print | sort)
        fi
        while IFS= read -r path; do
            [[ -n $path ]] || continue
            printf '%s\t%s\n' "$module" "$path" >> "$temporary/files"
        done <<< "$paths"
    done
}

# The order: each module after the modules it uses, worked out from their sources (the scanner's edges); modules
#  using nothing come first. A loop (two modules using each other) has no order: --write stops on it.
scan_files 0
"$scanner" "$temporary/files" 0 "$temporary/manual_errors" > "$temporary/edges"
awk -F'\t' '$1 != $2 && $1 != "_" && $2 != "_" && $3 != "data" { print $2, $1 }' "$temporary/edges" | sort -u > "$temporary/pairs"
# a use of another module's global orders them too, unless it makes a loop (then it's a local of the same name)
awk -F'\t' '$1 != $2 && $1 != "_" && $2 != "_" && $3 == "data" { print $2, $1 }' "$temporary/edges" | sort -u |
    while read -r pair; do
        grep -qxF "$pair" "$temporary/pairs" && continue
        { cat "$temporary/pairs"; printf '%s\n' "$pair"; } | tsort > /dev/null 2>&1 && printf '%s\n' "$pair" >> "$temporary/pairs"
        :
    done
if ! tsort "$temporary/pairs" > "$temporary/sorted" 2> "$temporary/loops" && [[ $mode == write ]]; then
    printf '%s\n' 'modules use each other in a loop, so they have no order:' >&2
    grep -v 'input contains a loop' "$temporary/loops" | sed 's/^tsort: /  /' | sort -u >&2
    exit 1
fi
order=()
for module in "${modules[@]}"; do grep -qx "$module" "$temporary/sorted" || order+=("$module"); done
while IFS= read -r module; do [[ -z ${known_modules[$module]:-} || $module == _ ]] || order+=("$module"); done < "$temporary/sorted"
# each module may use the modules before it
manifest=$temporary/declared
printf '_\n' > "$manifest"
for i in "${!order[@]}"; do
    printf '%s _' "${order[$i]}" >> "$manifest"
    for ((j = 0; j < i; j++)); do printf ' %s' "${order[$j]}" >> "$manifest"; done
    printf '\n' >> "$manifest"
done

if [[ $mode == universe || $mode == check-isolation ]]; then
    isolated=0
    if [[ $mode == check-isolation ]]; then
        isolated=1
    else
        while read -r module _; do [[ $module != "$target" ]] || isolated=1; done < "$manifest"
    fi
    scan_files "$isolated"
    "$scanner" "$temporary/files" "$isolated" "$temporary/manual_errors" \
        "$mode" "$target" "$manifest" "$temporary/imports" /dev/null
    exit 0
fi

if [[ $mode == report ]]; then
    printf '_\n' > "$temporary/order"
    printf '%s\n' "${order[@]}" >> "$temporary/order"
    "$scanner" "$temporary/files" 0 "$temporary/manual_errors" "$temporary/order" "$module_filter"
    exit 0
fi

# src/modules.h (main.c): each module's header in order, then their imports in it. A game's (gam/<game>/modules.h) the
#  same, its unit includes it (write_game_units in objects.sh) and its import calls import_<game>
name=zox
prefix=
if [[ -n $game ]]; then name=$game; prefix=$root/; fi
{
    printf '// Generated by bsh/devops/module_deps.sh --write, every build: the modules in the order they use each other\n'
    printf '#pragma once\n\n'
    for module in "${order[@]}"; do printf '#include "%s%s/_.h"\n' "$prefix" "$module"; done
    printf '\nstatic inline void import_%s(ecs* world) {\n    zox_module(%s);\n' "$name" "$name"
    [[ -n $game ]] || printf '    zox_add_module(core);\n'
    for module in "${order[@]}"; do printf '    zox_add_module(%s);\n' "${import_names[$module]}"; done
    printf '}\n'
} > "$temporary/generated"
# moved within the folder, so builds side by side each see a whole one
if ! cmp -s "$temporary/generated" "$root/modules.h"; then
    beside=$(mktemp "$root/modules.XXXXXX")
    cat "$temporary/generated" > "$beside"
    chmod 644 "$beside"
    mv -f "$beside" "$root/modules.h"
fi
