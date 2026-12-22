# list_callbacks <system|observer> <word> <folders..>: every one of the folders' systems or observers with word in its
#   name, files or query, a line each, tab between: name, file:line it's written at, file:line it's registered at, its
#   query (an observer's event first). Sourced by bsh/find/system.sh and observer.sh
#   - registered: a zox_..system.. call is a system's, a zox_on_.. or zox_observe.. an observer's
#   - none found: - for both, written but not running, or a rare one registered by a call of its own
#   - tests' own (tst/) are left out
list_callbacks() {
    local want="$1" word="$2"; shift 2
    local -A at=() query=() kind=()
    local file line text name calls lines i j call
    while IFS= read -r file; do
        mapfile -t lines < "${file}"
        mapfile -t calls < <(grep -nE '^ *zox_(on|observe|[A-Za-z0-9_]*system)[A-Za-z0-9_]*\(' "${file}" | cut -d: -f1)
        for i in "${calls[@]}"; do
            call=""
            for ((j = i - 1; j < ${#lines[@]} && j < i + 40; j++)); do
                text="${lines[j]%%//*}"; call+=" ${text#"${text%%[![:space:]]*}"}"
                [[ "${text}" == *\)\;* ]] && break
            done
            name="${call#*(}"; name="${name#"${name%%[![:space:]]*}"}"
            # a render system has its draw order first
            [[ "${name}" =~ ^[^a-z]*[0-9]+,[[:space:]]*(.*)$ ]] && name="${BASH_REMATCH[1]}"
            text="${name#*,}"; name="${name%%[^a-z0-9_]*}"
            [[ -n "${name}" ]] || continue
            text="${text%\);*}"; text="${text#"${text%%[![:space:]]*}"}"
            at["${name}"]="${file}:${i}"; query["${name}"]="${text}"
            kind["${name}"]=observer; [[ "${call%%(*}" == *system* ]] && kind["${name}"]=system
        done
    done < <(grep -rlE '^ *zox_(on|observe|[A-Za-z0-9_]*system)[A-Za-z0-9_]*\(' "$@" --include='*.c' | grep -v '/tst/')
    grep -rnE '^(static )?(inline )?void [a-z0-9_]+\(iter ?\* ?it\)' "$@" --include='*.c' | grep -vE '/tst/|system_name' |
        while IFS=: read -r file line text; do
            name="${text%%(*}"; name="${name##* }"
            is="${kind[${name}]:-}"
            [[ -n "${is}" ]] || { is=observer; [[ "${name}" == *_system ]] && is=system; }
            [[ "${is}" == "${want}" ]] || continue
            printf '%s\t%s\t%s\t%s\n' "${name}" "${file}:${line}" "${at[${name}]:--}" "${query[${name}]:--}"
        done | grep -iF -- "${word}" | sort || true
}

# pick_callback <system|observer> [word] [--module <name or folder>]: the tools' whole job
pick_callback() {
    local want="$1" word="" folder list; shift
    local folders=(src gam)
    while (($#)); do
        case "$1" in
            --module)
                folder="$(zox_pick=0 bash bsh/find/module.sh "${2:?a module}" |
                    grep -E "^${2}"$'\t'"|"$'\t'"${2%/}"$'\t' | head -1 | cut -f2)" || true
                [[ -n "${folder}" ]] || { echo "!! no module [${2}]" >&2; return 1; }
                folders=("${folder}"); shift 2 ;;
            *) word="$1"; shift ;;
        esac
    done
    list="$(list_callbacks "${want}" "${word}" "${folders[@]}")"
    [[ -n "${list}" ]] || { echo "!! no ${want} has [${word}] in ${folders[*]}" >&2; return 1; }
    pick_line "${want}" 'f={2}; r={3}; [ "$r" = - ] || { n=${r##*:}; sed -n "$n,$((n + 13))p" "${r%:*}"; echo; }; n=${f##*:}; sed -n "$((n > 6 ? n - 6 : 1)),$((n + 40))p" "${f%:*}"' <<< "${list}"
}
