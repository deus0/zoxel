#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."

limit=15
headings=0
sections=0
while (( $# )); do
    case "$1" in
        --all) limit=0; shift ;;
        --headings) headings=1; shift ;;
        --section) sections=1; shift ;;
        -h|--help) echo "Usage: bash bsh/docs/find.sh [--all] [--headings|--section] [--] regex [path ...]"; exit 0 ;;
        --) shift; break ;;
        *) break ;;
    esac
done
if (( ! $# )); then echo "Expected a search expression (see --help)" >&2; exit 2; fi
pattern=$1
shift
if (( ! $# )); then set -- doc; fi

search() {
    local -a status
    if (( headings && ! sections )); then
        rg --no-config -n --column --with-filename --color never -i -g '*.md' -e "$pattern" -- "$@" |
            rg --no-config --color never -e '^.*:[0-9]+:[0-9]+: {0,3}#{1,6}[[:space:]]'
        status=("${PIPESTATUS[@]}")
        if (( status[0] > 1 )); then return "${status[0]}"; fi
        return "${status[1]}"
    fi
    rg --no-config -n --column --with-filename --color never -i -g '*.md' -e "$pattern" -- "$@"
}

source bsh/docs/markdown.sh

read_sections() {
    local path=$1 line i fence= paragraph=0
    levels=()
    mapfile -t contents < "$path" || return
    for i in "${!contents[@]}"; do
        line=${contents[i]}
        if skip_fence "$line" || [[ $line != *[![:space:]]* ]]; then
            paragraph=0
        elif [[ $line =~ $atx_heading ]]; then
            levels[i]=${#BASH_REMATCH[1]}
            paragraph=0
        elif [[ $line =~ $setext_heading ]]; then
            if (( paragraph )); then
                if [[ ${BASH_REMATCH[1]} == =* ]]; then levels[i-1]=1
                else levels[i-1]=2
                fi
            fi
            paragraph=0
        else
            paragraph=1
        fi
    done
}

format_matches() {
    local LC_ALL=C
    local match path number column excerpt start end level
    local prefix suffix count=0 current_file= position=':([0-9]+):([0-9]+):'
    local -a contents levels
    while IFS= read -r match; do
        if [[ ! $match =~ $position ]]; then continue; fi
        path=${match%%"${BASH_REMATCH[0]}"*}
        excerpt=${match#*"${BASH_REMATCH[0]}"}
        number=${BASH_REMATCH[1]}
        column=${BASH_REMATCH[2]}
        if (( sections )); then
            if [[ $path != "$current_file" ]]; then
                read_sections "$path" || return 2
                current_file=$path
            fi
            start=$((number - 1))
            level=${levels[start]:-0}
            if (( ! level )); then continue; fi
            ((count += 1))
            if (( limit && count > limit )); then continue; fi
            for ((end = start + 1; end < ${#contents[@]}; end++)); do
                if (( ${levels[end]:-7} <= level )); then break; fi
            done
            while (( end > start + 1 )) && [[ -z ${contents[end-1]} ]]; do ((end -= 1)); done
            if (( count > 1 )); then printf '\n'; fi
            printf '%s\n' "${contents[@]:start:end-start}"
        else
            ((count += 1))
            if (( limit && count > limit )); then continue; fi
            if (( limit && ${#excerpt} > 180 )); then
                start=$((column > 60 ? column - 61 : 0))
                prefix= suffix=
                if (( start )); then prefix=...; fi
                if (( ${#excerpt} - start > 177 )); then suffix=...; fi
                excerpt=$prefix${excerpt:start:177}$suffix
            fi
            printf '%s:%s:%s\n' "$path" "$number" "$excerpt"
        fi
    done
    if (( limit && count > limit )); then
        if (( sections )); then printf '... %d more sections (use --all)\n' "$((count - limit))"
        else printf '... %d more matches (use --all)\n' "$((count - limit))"
        fi
    fi
    if (( ! count )); then return 1; fi
}

set +e
search "$@" | format_matches
status=("${PIPESTATUS[@]}")
if (( status[0] > 1 )); then exit "${status[0]}"; fi
exit "${status[1]}"
