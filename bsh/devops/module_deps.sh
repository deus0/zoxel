#!/usr/bin/env bash
# Report source-level module dependencies and generate the unity entry point.
set -euo pipefail
export LC_ALL=C
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd -- "$script_dir/../.."

usage() {
    cat <<'EOF'
usage: module_deps.sh [-h] [--list] [--write | --check | --check-isolation MODULE |
                      --universe UNIVERSE] [--module MODULE]

Report source-level module dependencies and generate the unity entry point.

options:
  -h, --help            show this help message and exit
  --list                list enrolled source modules, including core as _
  --write               regenerate src/modules.c
  --check               check src/modules.c for drift
  --check-isolation MODULE
                        validate an enrolled module and its closure
  --universe UNIVERSE   generate a standalone module include and import list
  --module MODULE       show dependencies to and from one source module
EOF
}

mode=report
module_filter=
target=
while (( $# )); do
    case $1 in
        -h|--help) usage; exit 0 ;;
        --list)
            [[ $mode == report ]] || { usage >&2; exit 2; }
            mode=list
            ;;
        --write|--check)
            [[ $mode == report ]] || { usage >&2; exit 2; }
            mode=${1#--}
            ;;
        --check-isolation|--universe|--module)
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

temporary=$(mktemp -d)
manifest=bsh/devops/module_dependencies.txt
created_manifest=0
if [[ ! -f $manifest ]]; then
    created_manifest=1
    printf '_\n' > "$manifest"
    ordered=("_")
    while IFS= read -r line; do
        if [[ $line =~ ^#include\ \"([a-zA-Z_][a-zA-Z_0-9]*)/_\.c\" ]]; then
            module=${BASH_REMATCH[1]}
            printf '%s' "$module" >> "$manifest"
            for dependency in "${ordered[@]}"; do printf ' %s' "$dependency" >> "$manifest"; done
            printf '\n' >> "$manifest"
            ordered+=("$module")
        fi
    done < src/modules.c
fi
trap 'rm -rf -- "$temporary"; (( ! created_manifest )) || rm -f -- "$manifest"' EXIT

scanner="$temporary/module_graph"
"${CC:-cc}" -std=gnu99 -O2 "$script_dir/module_graph.c" -o "$scanner"

modules=()
declare -A import_names=() import_seen=() known_modules=([_]=_)
for path in src/*/_.c; do
    [[ -f $path ]] || continue
    module=${path#src/}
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
if [[ $mode == list ]]; then
    printf '_\n'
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
    for module in _ "${modules[@]}"; do
        if (( isolated )); then
            paths=$(find "src/$module" -type f \( -name '*.c' -o -name '*.h' \) -print | sort)
        else
            paths=$(find "src/$module" -type f -name '*.c' -print | sort)
        fi
        while IFS= read -r path; do
            [[ -n $path ]] || continue
            [[ $path != src/collections/arrays/* ]] || continue
            printf '%s\t%s\n' "$module" "$path" >> "$temporary/files"
        done <<< "$paths"
    done
}

first_error() {
    local module=$1 log=$2 line
    line=$(sed -nE 's/^([^[:space:]:]+):([0-9]+):[0-9]+: (fatal )?error: (.*)$/  '"$module"': \1:\2: \4/p' "$log" | sed -n '1p')
    if [[ -z $line ]]; then line="  $module: $(tail -n 1 "$log")"; fi
    printf '%s\n' "$line"
}

compile_order() {
    local flags=(gcc -std=gnu99 -Werror=implicit-function-declaration -Werror=implicit-int
        -fmax-errors=1 -Isrc -Iinc/flecs -Iext/sdl3/include
        -Dzox_linux -Dzox_debug -Dzox_tests -Dzox_logs -Dzox_opengl -Dzox_sdl -Dzox_sdl3 -Dflecssource)
    local header="$temporary/prefix.h"
    printf '%s\n' '#include "defines.c"' '#include "includes.c"' '#include "_/_.c"' \
        '#include "controllers/tst/fixtures.h"' '#include "maths/_.c"' > "$header"
    includes=(maths)
    declare -A pending=()
    local module
    for module in "${modules[@]}"; do [[ $module == maths ]] || pending[$module]=1; done
    while (( ${#pending[@]} )); do
        if ! "${flags[@]}" -x c-header "$header" -o "$header.gch" > "$temporary/prefix.log" 2>&1; then
            printf 'the placed modules do not compile together:\n' >&2
            cat "$temporary/prefix.log" >&2
            exit 1
        fi
        local sorted=() pids=() probed=() ready=()
        for module in "${modules[@]}"; do [[ -n ${pending[$module]:-} ]] && sorted+=("$module"); done
        for module in "${sorted[@]}"; do
            "${flags[@]}" -include "$header" -fsyntax-only "src/$module/_.c" > "$temporary/$module.log" 2>&1 &
            pids+=("$!")
            probed+=("$module")
            if (( ${#pids[@]} == 4 )); then
                local i
                for i in "${!pids[@]}"; do
                    if wait "${pids[$i]}"; then ready+=("${probed[$i]}"); fi
                done
                pids=()
                probed=()
            fi
        done
        local i
        for i in "${!pids[@]}"; do
            if wait "${pids[$i]}"; then ready+=("${probed[$i]}"); fi
        done
        if (( ${#ready[@]} == 0 )); then
            printf 'no remaining module compiles after: %s\n' "${includes[${#includes[@]}-1]}" >&2
            for module in "${sorted[@]}"; do first_error "$module" "$temporary/$module.log" >&2; done
            exit 1
        fi
        includes+=("")
        includes+=("${ready[@]}")
        for module in "${ready[@]}"; do
            printf '#include "%s/_.c"\n' "$module" >> "$header"
            unset 'pending[$module]'
        done
    done
}

generate() {
    local name
    printf '// Generated by bsh/devops/module_deps.sh.\n\n'
    for name in "${includes[@]}"; do
        if [[ $name == transforms ]]; then
            printf '#ifdef zox_split_transforms\n#include "transforms/_.h"\n#else\n#include "transforms/_.c"\n#endif\n'
        elif [[ -n $name ]]; then
            printf '#include "%s/_.c"\n' "$name"
        else
            printf '\n'
        fi
    done
    printf '\nvoid import_zox(ecs* world) {\n    zox_module(zox);\n'
    for name in "${imports[@]}"; do
        if [[ -n $name ]]; then printf '    zox_add_module(%s);\n' "$name"; else printf '\n'; fi
    done
    printf '}\n'
}

if [[ $mode == universe || $mode == check-isolation ]]; then
    isolated=0
    if [[ $mode == check-isolation ]]; then
        isolated=1
    else
        while read -r module _; do [[ $module != "$target" ]] || isolated=1; done < "$manifest"
    fi
    scan_files "$isolated"
    "$scanner" "$temporary/files" "$isolated" "$temporary/manual_errors" \
        "$mode" "$target" "$manifest" "$temporary/imports" src/modules.c
    exit 0
fi

compile_order
if [[ $mode == report ]]; then
    : > "$temporary/order"
    printf '_\n' > "$temporary/order"
    for module in "${includes[@]}"; do [[ -z $module ]] || printf '%s\n' "$module" >> "$temporary/order"; done
    scan_files 0
    "$scanner" "$temporary/files" 0 "$temporary/manual_errors" "$temporary/order" "$module_filter"
    exit 0
fi

scan_files 0
"$scanner" "$temporary/files" 0 "$temporary/manual_errors" > "$temporary/edges"
declare -A runtime=()
while IFS=$'\t' read -r consumer provider kind name path line; do
    if [[ $kind != symbol && $consumer != _ && $provider != _ && -n ${known_modules[$consumer]:-} && -n ${known_modules[$provider]:-} ]]; then
        runtime[$consumer]="${runtime[$consumer]:-} $provider"
    fi
done < "$temporary/edges"
pending=()
for module in "${includes[@]}"; do [[ -z $module ]] || pending+=("$module"); done
imports=(core)
declare -A starts=()
for i in "${!includes[@]}"; do [[ -n ${includes[$i]} ]] || starts[${includes[$((i + 1))]:-}]=1; done
while (( ${#pending[@]} )); do
    selected=
    for module in "${pending[@]}"; do
        blocked=0
        for provider in ${runtime[$module]:-}; do
            for other in "${pending[@]}"; do [[ $provider != "$other" ]] || blocked=1; done
        done
        if (( ! blocked )); then selected=$module; break; fi
    done
    if [[ -z $selected ]]; then
        printf 'unresolved registration dependencies: %s\n' "${pending[*]}" >&2
        exit 1
    fi
    [[ -z ${starts[$selected]:-} ]] || imports+=("")
    imports+=("${import_names[$selected]}")
    remaining=()
    for module in "${pending[@]}"; do [[ $module == "$selected" ]] || remaining+=("$module"); done
    pending=("${remaining[@]}")
done
generate > "$temporary/generated"
if [[ $mode == write ]]; then
    cmp -s "$temporary/generated" src/modules.c || cp "$temporary/generated" src/modules.c
elif ! cmp -s "$temporary/generated" src/modules.c; then
    printf '%s\n' 'src/modules.c is stale. Run bsh/devops/module_deps.sh --write' >&2
    exit 1
fi
