#!/usr/bin/env bash
# Lint: an exclusive link cleared then set again in one go (doc/patterns/links.md), run by bash bsh/tst.sh lint_links
#  - queued together the unlink lands last and the new target is lost: linking alone replaces it
#  - flags an unlink of an exclusive link (zoxd_nf_link) then a link of the same one on the same entity within 12
#    lines, in the same scope (a line out of the unlink's indent ends it, so an if and its else are fine)
#  - prints each as file:line, exit 1 if any; reads the folders given, src and gam without any, tests left out
#  - needs only bash and grep
cd "$(dirname "$0")/../.." || exit 2
roots=("$@")
(( ${#roots[@]} )) || roots=(src gam)
declare -A exclusive=()
while read -r name; do
    exclusive[$name]=1
done < <(grep -rhoE --include='*.c' '^\s*zoxd_nf_link\(\w+\)' "${roots[@]}" | grep -oE '\w+\)$' | tr -d ')')
problems=0 unlinks=0
unlink_call='^( *)zox_unlink(_all)?\(world, ([^,]+), (\w+)'
while IFS=: read -r file line code; do
    [[ "$code" =~ $unlink_call ]] || continue
    indent=${#BASH_REMATCH[1]} e=${BASH_REMATCH[3]} link=${BASH_REMATCH[4]}
    [[ -n "${exclusive[$link]:-}" ]] || continue
    unlinks=$((unlinks + 1))
    mapfile -t -s "$line" -n 12 after < "$file"
    for next in "${after[@]}"; do
        text=${next#"${next%%[! ]*}"}
        [[ -z "$text" || "$text" == //* ]] && continue
        (( ${#next} - ${#text} < indent )) && break
        if [[ "$text" == *"zox_link(world, $e, $link,"* || "$text" == *"zox_set_link(world, $e, $link,"* ]]; then
            echo "$file:$line: [$link] of [$e] unlinked then linked, link it alone (doc/patterns/links.md)"
            problems=$((problems + 1))
            break
        fi
    done
done < <(grep -rnE --include='*.c' '^ *zox_unlink(_all)?\(' "${roots[@]}" | grep -v '/tst/')
result=PASSED
(( problems )) && result=FAILED
echo "[tst] [lint_links] $result [${#exclusive[@]}] exclusive links, [$unlinks] unlinks, [$problems] problems"
(( ! problems ))
