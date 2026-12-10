#!/usr/bin/env bash
# Render public component types and shared function declarations for each module.
set -euo pipefail
export LC_ALL=C

if (( $# < 2 )); then
    printf 'usage: %s signatures module...\n' "$0" >&2
    exit 2
fi
signatures=$1
shift
temporary=$(mktemp -d)
trap 'rm -rf -- "$temporary"' EXIT

owner_of() {
    local path=$1 module best=
    for module in "${modules[@]}"; do
        if [[ $path == "$module/"* && ${#module} -gt ${#best} ]]; then best=$module; fi
    done
    printf '%s\n' "$best"
}
read_words() {
    local text=$1 word
    words=()
    while [[ $text =~ [A-Za-z0-9_]+ ]]; do
        word=${BASH_REMATCH[0]}
        words+=("$word")
        text=${text#*"$word"}
    done
}
append_output() {
    local module=$1 definition=$2
    if [[ -z ${output_seen[$module]:-} ]]; then
        output_seen[$module]=1
        output_modules+=("$module")
    fi
    output[$module]+="$definition"$'\n'
}
emit_type() {
    local name=$1 module definition word
    [[ -z ${emitted[$name]:-} && -n ${type_definition[$name]:-} ]] || return 0
    emitted[$name]=1
    module=${type_owner[$name]}
    definition=${type_definition[$name]}
    read_words "$definition"
    for word in "${words[@]}"; do [[ $word == "$name" ]] || emit_type "$word"; done
    append_output "$module" "$definition"
}
extract_types() {
    local source=$1 module=$2
    local rest=$source before match body previous open after_open closing piece tail end statement name
    while [[ $rest =~ typedef[[:space:]]+ ]]; do
        match=${BASH_REMATCH[0]}
        before=${rest%%"$match"*}
        previous=${before: -1}
        if [[ $previous =~ [A-Za-z0-9_] ]]; then
            rest=${rest#*typedef}
            continue
        fi
        body=${rest#*typedef}
        body=typedef${body#typedef}
        if [[ $body =~ ^typedef[[:space:]]+struct([[:space:]]+[A-Za-z_][A-Za-z0-9_]*)?[[:space:]]*\{ ]]; then
            before=${body%%\{*}
            open=${#before}
            after_open=${body:open+1}
            [[ $after_open == *\}* ]] || break
            piece=${after_open%%\}*}
            closing=$((open + 1 + ${#piece}))
            tail=${body:closing+1}
            if [[ $piece == *[\{\}]* || ! $tail =~ ^[[:space:]]*[A-Za-z_][A-Za-z0-9_]*[[:space:]]*\; ]]; then
                rest=${rest#*typedef}
                continue
            fi
            [[ $tail =~ ^[[:space:]]*[A-Za-z_][A-Za-z0-9_]*[[:space:]]*\; ]]
            end=$((closing + ${#BASH_REMATCH[0]} + 1))
        else
            [[ $body == *\;* ]] || break
            statement=${body%%;*}
            end=$((${#statement} + 1))
        fi
        statement=${body:0:end}
        name=
        if [[ $statement =~ ^typedef[[:space:]]+struct([[:space:]]+[A-Za-z_][A-Za-z0-9_]*)?[[:space:]]*\{ ]]; then
            tail=${statement##*\}}
            [[ $tail =~ [A-Za-z_][A-Za-z0-9_]* ]] && name=${BASH_REMATCH[0]}
        elif [[ $statement =~ \([[:space:]]*\*[[:space:]]*([A-Za-z_][A-Za-z0-9_]*)[[:space:]]*\) ]]; then
            name=${BASH_REMATCH[1]}
        else
            tail=${statement%;}
            if [[ $tail =~ ^typedef[[:space:]]+[A-Za-z0-9_[:space:]\*]+$ && $tail =~ ([A-Za-z_][A-Za-z0-9_]*)[[:space:]]*$ ]]; then
                name=${BASH_REMATCH[1]}
            fi
        fi
        if [[ -n $name ]]; then
            type_owner[$name]=$module
            type_definition[$name]=$statement
        fi
        rest=${body:end}
    done
}
clean_source() {
    local rest=$1 result= prefix choice position candidate end content slashes
    while [[ -n $rest ]]; do
        choice=
        position=${#rest}
        for candidate in '//' '/*' '"'; do
            if [[ $rest == *"$candidate"* ]]; then
                prefix=${rest%%"$candidate"*}
                if (( ${#prefix} < position )); then
                    position=${#prefix}
                    choice=$candidate
                fi
            fi
        done
        if [[ -z $choice ]]; then result+=$rest; break; fi
        prefix=${rest:0:position}
        result+=$prefix
        rest=${rest:position}
        case $choice in
            //)
                rest=${rest:2}
                if [[ $rest == *$'\n'* ]]; then
                    content=${rest%%$'\n'*}
                    result+=' '$'\n'
                    rest=${rest#*$'\n'}
                else
                    result+=' '
                    rest=
                fi
                ;;
            '/*')
                rest=${rest:2}
                if [[ $rest == *'*/'* ]]; then
                    result+=' '
                    rest=${rest#*\*/}
                else
                    result+=' '
                    rest=
                fi
                ;;
            '"')
                rest=${rest:1}
                result+=' '
                while [[ $rest == *'"'* ]]; do
                    content=${rest%%\"*}
                    rest=${rest#*\"}
                    slashes=0
                    while (( ${#content} > slashes )) && [[ ${content:${#content}-slashes-1:1} == '\\' ]]; do slashes=$((slashes + 1)); done
                    (( slashes % 2 == 1 )) || break
                done
                ;;
        esac
    done
    cleaned=$result
}

modules=("$@")
declare -A module_set=()
for module in "${modules[@]}"; do module_set[$module]=1; done
declare -A chunk_files=() maths_files=() output_seen=() output=()
declare -A type_owner=() type_definition=() emitted=()
chunk_modules=()
maths_modules=()
declaration_modules=()
declare -A declaration_seen=()
declarations=()
module=
while IFS= read -r line || [[ -n $line ]]; do
    if [[ $line =~ ^#\ [0-9]+\ \"([^\"]+)\" ]]; then
        path=${BASH_REMATCH[1]}
        module=$(owner_of "$path")
        name=${path##*/}
        [[ $path == src/_/dat/_.c || $name == component_ids.c || $name == spinlock_type.c ||
            $name == check.c || $name == query.c ]] && shared=1 || shared=0
        [[ ( $module == src/maths && $path != src/maths/fun/rand.c ) ||
            ( $path == src/_/* && $path != src/_/flecs/mcr/* && $path != src/_/tst/* &&
                $path != src/_/flecs/fun/spinlock_inline.c && $path != src/_/dat/enums.c ) ||
            $path == src/_/flecs/mcr/children.c || $path == src/_/flecs/mcr/prefab.c ]] && is_maths=1 || is_maths=0
    elif [[ -n $module ]]; then
        if (( is_maths && ! shared )); then
            if [[ -z ${maths_files[$module]:-} ]]; then
                maths_files[$module]=$temporary/maths.${#maths_modules[@]}
                maths_modules+=("$module")
            fi
            printf '%s\n' "$line" >> "${maths_files[$module]}"
        fi
        if (( ! shared )); then
            if [[ -z ${chunk_files[$module]:-} ]]; then
                chunk_files[$module]=$temporary/chunk.${#chunk_modules[@]}
                chunk_modules+=("$module")
            fi
            printf '%s\n' "$line" >> "${chunk_files[$module]}"
        fi
        rest=$line
        while [[ $rest =~ zox_header_(tag|component|value)\(([^()]*)\) ]]; do
            declarations+=("$module"$'\034'"${BASH_REMATCH[1]}"$'\034'"${BASH_REMATCH[2]}")
            if [[ -z ${declaration_seen[$module]:-} ]]; then
                declaration_seen[$module]=1
                declaration_modules+=("$module")
            fi
            rest=${rest#*"${BASH_REMATCH[0]}"}
        done
    fi
done

for module in "${chunk_modules[@]}"; do
    extract_types "$(< "${chunk_files[$module]}")" "$module"
done

declare -A candidate_module=() candidate_prototype=() public=()
while IFS= read -r line || [[ -n $line ]]; do
    [[ $line =~ ^/\*\ (src/[^:]+):[0-9]+:[NO]F\ \*/\ extern\ (.*)$ ]] || continue
    path=${BASH_REMATCH[1]}
    prototype=${BASH_REMATCH[2]}
    module=$(owner_of "$path")
    [[ -n $module ]] || continue
    prototype=${prototype%%;*}
    [[ $prototype =~ ([A-Za-z0-9_]+)\ \( ]] || continue
    name=${BASH_REMATCH[1]}
    [[ $name == import_* ]] && continue
    prototype=${prototype/"$name ("/"$name("}
    while [[ $prototype =~ const\ (const\ )+ ]]; do
        prototype=${prototype/"${BASH_REMATCH[0]}"/const }
    done
    candidate_module[$name]=$module
    candidate_prototype[$name]="$prototype;"
done < "$signatures"

roots=(src)
[[ ! -d gam ]] || roots+=(gam)
while IFS= read -r path; do
    [[ -n $path ]] || continue
    module=$(owner_of "$path")
    clean_source "$(< "$path")"
    scan=${cleaned//[^A-Za-z0-9_]/ }
    for name in $scan; do
        if [[ -n ${candidate_module[$name]:-} ]] && [[ ${candidate_module[$name]} != "$module" || ${path##*/} == component_registration.c ]]; then
            public[$name]=1
        fi
    done
done < <(find "${roots[@]}" -type f -name '*.c' -print)

for module in "${declaration_modules[@]}"; do
    for record in "${declarations[@]}"; do
        IFS=$'\034' read -r declaration_module kind args <<< "$record"
        [[ $declaration_module == "$module" ]] || continue
        case $kind in
            value)
                read_words "${args#*,}"
                for word in "${words[@]}"; do emit_type "$word"; done
                append_output "$module" "zoxc_extern($args);"
                ;;
            component)
                if [[ -z ${type_definition[$args]:-} ]]; then
                    printf '%s: missing typedef for %s\n' "$module" "$args" >&2
                    exit 1
                fi
                emit_type "$args"
                append_output "$module" "zoxc_id_extern($args);"
                ;;
            tag) append_output "$module" "zox_tag_extern($args);" ;;
        esac
    done
done
for module in "${declaration_modules[@]}"; do
    for record in "${declarations[@]}"; do
        IFS=$'\034' read -r declaration_module kind name <<< "$record"
        [[ $declaration_module == "$module" && $kind == component ]] || continue
        if [[ ${type_definition[$name]:-} == *'spinlock lock;'* ]]; then
            append_output "$module" "void dispose_$name($name *ptr);"
            append_output "$module" "void initialize_$name($name *ptr, int length);"
        fi
    done
done
for module in "${chunk_modules[@]}"; do
    [[ $module == src/transforms || $module == src/transforms/* ]] || continue
    while IFS= read -r line || [[ -n $line ]]; do
        if [[ $line =~ ^(entity|float|uint)\ ([A-Za-z0-9_]+)[[:space:]]*(=[^\;]+)?\; ]]; then
            append_output "$module" "extern ${BASH_REMATCH[1]} ${BASH_REMATCH[2]};"
        fi
    done < "${chunk_files[$module]}"
done

if (( ${#public[@]} )); then
    mapfile -t public_names < <(printf '%s\n' "${!public[@]}" | sort)
    for name in "${public_names[@]}"; do
        read_words "${candidate_prototype[$name]}"
        for word in "${words[@]}"; do emit_type "$word"; done
        append_output "${candidate_module[$name]}" "${candidate_prototype[$name]}"
    done
fi

declare -A entry_module=() entry_start=() entry_definition=()
extract_inline() {
    local source=$1 module=$2
    local offset=0 rest=$source match before start segment marker open header name content close definition
    while [[ $rest =~ (^|$'\n')static\ inline\  ]]; do
        match=${BASH_REMATCH[0]}
        before=${rest%%"$match"*}
        start=$((offset + ${#before}))
        if [[ ${match:0:1} == $'\n' ]]; then start=$((start + 1)); fi
        segment=${source:start}
        [[ $segment =~ [\;\{\}] ]] || break
        marker=${BASH_REMATCH[0]}
        [[ $marker == '{' ]] || { offset=$((start + 14)); rest=${source:offset}; continue; }
        before=${segment%%"$marker"*}
        open=$((start + ${#before}))
        header=${source:start:open-start}
        if [[ ! $header =~ ^static\ inline\ [A-Za-z0-9_\ \*]+\([^\;\{\}]*\)[[:space:]]*$ ]]; then
            offset=$((start + 14))
            rest=${source:offset}
            continue
        fi
        before=${header%%\(*}
        [[ $before =~ ([A-Za-z_][A-Za-z0-9_]*)[[:space:]]*$ ]] || { offset=$((start + 14)); rest=${source:offset}; continue; }
        name=${BASH_REMATCH[1]}
        segment=${source:open+1}
        [[ $segment == *$'\n}'* ]] || break
        content=${segment%%$'\n}'*}
        close=$((open + 1 + ${#content} + 1))
        definition=${source:start:close-start+1}
        entry_module[$name]=$module
        entry_start[$name]=$start
        entry_definition[$name]=$definition
        offset=$((close + 1))
        rest=${source:offset}
    done
}
extract_constants() {
    local source=$1 module=$2
    local offset=0 rest=$source match before start segment end definition header name
    while [[ $rest =~ (^|$'\n')static\ const\  ]]; do
        match=${BASH_REMATCH[0]}
        before=${rest%%"$match"*}
        start=$((offset + ${#before}))
        if [[ ${match:0:1} == $'\n' ]]; then start=$((start + 1)); fi
        segment=${source:start}
        [[ $segment == *\;* ]] || break
        definition=${segment%%;*}
        end=$((start + ${#definition} + 1))
        definition+=\;
        if [[ $definition =~ ^static\ const\ [A-Za-z0-9_]+\ [A-Za-z0-9_]+[[:space:]]*\= ]]; then
            header=${definition%%=*}
            read_words "$header"
            name=${words[-1]}
            entry_module[$name]=$module
            entry_start[$name]=$start
            entry_definition[$name]=$definition
        fi
        offset=$end
        rest=${source:offset}
    done
}
for module in "${maths_modules[@]}"; do
    source=$(< "${maths_files[$module]}")
    extract_inline "$source" "$module"
    extract_constants "$source" "$module"
done

declare -A reference_words=() required=()
while IFS= read -r path; do
    [[ -n $path ]] || continue
    scan=$(< "$path")
    scan=${scan//[^A-Za-z0-9_]/ }
    for word in $scan; do reference_words[$word]=1; done
done < <(find "${roots[@]}" -type f -name '*.c' -print)
for name in "${!entry_definition[@]}"; do
    [[ -z ${reference_words[$name]:-} ]] || required[$name]=1
done
while :; do
    changed=0
    for name in "${!required[@]}"; do
        read_words "${entry_definition[$name]}"
        for word in "${words[@]}"; do
            if [[ -n ${entry_definition[$word]:-} && -z ${required[$word]:-} ]]; then
                required[$word]=1
                changed=1
            fi
        done
    done
    (( changed )) || break
done
required_names=("${!required[@]}")
for ((i = 1; i < ${#required_names[@]}; i++)); do
    name=${required_names[$i]}
    j=$((i - 1))
    while (( j >= 0 )); do
        other=${required_names[$j]}
        if [[ ${entry_module[$name]} < ${entry_module[$other]} ]] ||
            { [[ ${entry_module[$name]} == "${entry_module[$other]}" ]] && (( ${entry_start[$name]} < ${entry_start[$other]} )); }; then
            required_names[j + 1]=$other
            j=$((j - 1))
        else
            break
        fi
    done
    required_names[j + 1]=$name
done
for name in "${required_names[@]}"; do
    read_words "${entry_definition[$name]}"
    for word in "${words[@]}"; do emit_type "$word"; done
    append_output "${entry_module[$name]}" "${entry_definition[$name]}"
done

for module in "${output_modules[@]}"; do
    body=${output[$module]}
    body=${body%$'\n'}
    while IFS= read -r line || [[ -n $line ]]; do
        line="${line%"${line##*[![:space:]]}"}"
        printf '%s %s\n' "$module" "$line"
    done <<< "$body"
done
