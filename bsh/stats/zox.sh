#!/usr/bin/env bash
# Whole C/H codebase breakdown, using module.sh for one row per source root or module.
set -euo pipefail
export LC_ALL=C
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."

collect() {
    bash bsh/stats/module.sh --tsv --shallow src
    for path in src/*; do
        [[ -d $path && -f $path/_.c ]] || continue
        bash bsh/stats/module.sh --tsv "${path#src/}"
    done
    bash bsh/stats/module.sh --tsv --shallow gam
    for path in gam/*; do
        [[ -d $path && -f $path/_.c ]] || continue
        bash bsh/stats/module.sh --tsv "$path"
    done
}

rows=()
files=0 directories=0 lines=0 production=0 tests=0 comments=0 blank=0
functions=0 external=0 static=0 inline=0 macros=0 components=0 tags=0 systems=0 observers=0 externs=0 manual_externs=0
while IFS=$'\t' read -r name f d l p t c b fn ex st in m co ta sy ob exs mex; do
    [[ -n $name ]] || continue
    [[ $name != src ]] || name='src/(root)'
    [[ $name != gam ]] || name='gam/(root)'
    rows+=("$name"$'\t'"$f"$'\t'"$l"$'\t'"$p"$'\t'"$t"$'\t'"$fn"$'\t'"$m"$'\t'"$exs"$'\t'"$mex")
    files=$(( files + f ))
    directories=$(( directories + d ))
    lines=$(( lines + l ))
    production=$(( production + p ))
    tests=$(( tests + t ))
    comments=$(( comments + c ))
    blank=$(( blank + b ))
    functions=$(( functions + fn ))
    external=$(( external + ex ))
    static=$(( static + st ))
    inline=$(( inline + in ))
    macros=$(( macros + m ))
    components=$(( components + co ))
    tags=$(( tags + ta ))
    systems=$(( systems + sy ))
    observers=$(( observers + ob ))
    externs=$(( externs + exs ))
    manual_externs=$(( manual_externs + mex ))
done < <(collect)

if (( ! ${#rows[@]} )); then
    printf 'no C/H sources found\n' >&2
    exit 1
fi
printf 'Zox C/H codebase: src + gam\n'
printf '%-24s %7s %9s %9s %8s %9s %8s %8s %8s\n' source files lines production tests functions macros externs manual
while IFS=$'\t' read -r name f l p t fn m exs mex; do
    printf '%-24s %7s %9s %9s %8s %9s %8s %8s %8s\n' "$name" "$f" "$l" "$p" "$t" "$fn" "$m" "$exs" "$mex"
done < <(printf '%s\n' "${rows[@]}" | sort -t $'\t' -k4,4nr)
printf '%-24s %7s %9s %9s %8s %9s %8s %8s %8s\n' TOTAL "$files" "$lines" "$production" "$tests" "$functions" "$macros" "$externs" "$manual_externs"
printf '\nDirectories: %s; comments: %s; blank: %s\n' "$directories" "$comments" "$blank"
printf 'Functions: %s external, %s static, %s static inline\n' "$external" "$static" "$inline"
printf 'ECS declarations: %s components, %s tags, %s systems; %s observer registrations\n' \
    "$components" "$tags" "$systems" "$observers"
printf 'Externs count declaration lines; manual excludes generated headers.\n'
printf '\nDrill down: bash bsh/stats/module.sh <module> (for example: _ or rendering)\n'
printf 'Function counts use module.sh source-pattern matching; multiline signatures are not counted.\n'
