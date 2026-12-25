#!/usr/bin/env bash
# compile_engine_objects runs inside build_engine with its flags, its shared cache and its target folder.
# A split module is an object of its own, shared by every target built with the same flags; the target's own unit
#  (main.c, module_main.c) and its link sit in the target folder.

# every module compiles on its own: core, then src/modules.h's (the order they use each other, module_deps.sh --write)
split_modules() { printf '_\n'; sed -nE 's/^#include "([a-z_0-9]+)\/_\.h"$/\1/p' src/modules.h; }

# write_split_units folder: writes each split module's unit there (core.c, maths.c..) and prints their paths, a module
#  sees the headers of those before it (compile them with -Isrc)
write_split_units() {
    local folder=$1 module name lower unit
    mkdir -p "$folder"
    for module in $(split_modules); do
        name=$module
        [[ $name == _ ]] && name=core
        unit=$(
            # as main.c starts: core
            [[ $module == _ ]] || printf '#include "%s"\n' defines.c includes.c _/_.h
            for lower in $(split_modules); do
                [[ $lower == "$module" ]] && break
                [[ $lower == _ ]] && continue
                printf '#include "%s/_.h"\n' "$lower"
            done
            printf '#include "%s/_.c"\n' "$module"
        )
        [[ $(cat "$folder/$name.c" 2> /dev/null) == "$unit" ]] || printf '%s\n' "$unit" > "$folder/$name.c"
        printf '%s\n' "$folder/$name.c"
    done
}

# a game's sub modules (gam/<game>/<module>/, those with an import), in the order they use each other: none for a small game
game_modules() {
    [[ ! -f gam/$1/modules.h ]] || sed -nE "s/^#include \"gam\/$1\/([a-z_0-9]+)\/_\.h\"\$/\1/p" "gam/$1/modules.h"
}

# write_unit path includes...: writes a unit of these includes, only if it's another, and prints its path
write_unit() {
    local unit=$1 text
    shift
    text=$(printf '#include "%s"\n' "$@")
    [[ $(cat "$unit" 2> /dev/null) == "$text" ]] || printf '%s\n' "$text" > "$unit"
    printf '%s\n' "$unit"
}

# write_game_units folder game: the game, a module on top (game.c), and each of its sub modules under it (game_<module>.c):
#  every engine module's header, those of its sub modules before it, then its _.c (compile with -Isrc)
write_game_units() {
    local module
    local -a lower=(defines.c includes.c _/_.h modules.h)
    mkdir -p "$1"
    for module in $(game_modules "$2"); do
        write_unit "$1/game_$module.c" "${lower[@]}" "gam/$2/$module/_.c"
        lower+=("gam/$2/$module/_.h")
    done
    [[ ! -f gam/$2/modules.h ]] || lower=(defines.c includes.c _/_.h modules.h "gam/$2/modules.h")
    write_unit "$1/game.c" "${lower[@]}" "gam/$2/_.c"
}

object_needs_build() {
    local source=$1 object=$2 dependencies=$3 line path
    [[ -f $object && -s $dependencies && ! $source -nt $object ]] || return 0
    # GCC -MP writes one empty rule per included file after its dependency list (on windows its lines end in \r).
    while IFS= read -r line; do
        line=${line%$'\r'}
        [[ $line == *: ]] || continue
        path=${line%:}
        path=${path//\\ / }
        path=${path//\\#/#}
        path=${path//'$$'/'$'}
        [[ -e $path && ! $path -nt $object ]] || return 0
    done < "$dependencies"
    return 1
}

# compile_object source object_folder name flags: compiles it if it or anything it includes changed
#  - the object's time is when its compile began: a file saved during it is newer than the object, so built next time
compile_object() {
    local source=$1 folder=$2 name=$3 flags=$4
    local object="$folder/$name.o" dep="$folder/$name.d" stage
    if object_needs_build "$source" "$object" "$dep"; then
        echo "+ Compiling [$source]"
        stage=$(mktemp -d "$folder/.build.XXXXXX")
        : > "$stage/began"
        if ! ${compile_launcher} $compiler $flags -MMD -MP -MF "$stage/$name.d" -MT "$object" -c "$source" -o "$stage/$name.o"; then
            rm -rf -- "$stage"
            return 1
        fi
        touch -r "$stage/began" "$stage/$name.o"
        mv "$stage/$name.d" "$dep"
        mv "$stage/$name.o" "$object"
        rm -rf -- "$stage"
        relink=1
    fi
}

compile_engine_objects() (
    mkdir -p "$cache" "$target"
    local source name module lib library relink=0 engine=$target/$engine_name
    local -a objects=() game_libraries=() library_flags=()
    for source in $sources; do
        name=${source##*/}
        name=${name%.c}
        if [[ $source == inc/* ]]; then
            compile_object "$source" "$cache" "$name" "$shared_flags" || return 1
            objects+=("$cache/$name.o")
        else
            compile_object "$source" "$target" "$name" "$flags" || return 1
            objects+=("$target/$name.o")
        fi
    done
    # the game's own, in the target's folder
    if [[ -z $module_name ]]; then
        for source in $(write_game_units "$target" "$game_name"); do
            name=${source##*/}
            name=${name%.c}
            compile_object "$source" "$target" "$name" "$flags -Isrc" || return 1
            # a library of its own (build.sh --libraries), the game on top stays in the program
            if [[ ${libraries:-0} == 1 && $name != game ]]; then
                library="$target/lib$name.so"
                game_libraries+=("$library")
                if [[ ! -f $library || $target/$name.o -nt $library ]]; then
                    echo "+ Linking [$library]"
                    $compiler $flags -shared "$target/$name.o" -o "$library.$$" || return 1
                    mv "$library.$$" "$library"
                fi
            else
                objects+=("$target/$name.o")
            fi
        done
    fi
    # a split module is linked when a linked unit includes its header (the target's, then each split module's own)
    local -A linked=()
    local deps changed=1 folder unit_flags
    local -a split=( $(split_modules) )
    write_split_units "$cache/units" > /dev/null
    # a module reading the target's defines (zox_module_universe, zox_game), or a macro a lower header defines by them
    #  (rendering's zox_tst_renderer_setup_or), is compiled for the target, in its folder
    local -A for_target=()
    local reads='zox_module_universe|zox_game\b' defined
    for module in "${split[@]}"; do
        if grep -rqE "$reads" "src/$module" --include='*.c'; then for_target[$module]=1; fi
        defined=$(awk '/^#if.*(zox_module_universe|zox_game)/ { d = 1; n = 0; next }
            d && /^#if/ { n++ } d && /^#endif/ { if (n-- == 0) d = 0 }
            d && /^#define/ { print $2 }' "src/$module/_.h" 2> /dev/null | sed 's/(.*//' | sort -u | paste -sd'|')
        [[ -z $defined ]] || reads+="|\\b($defined)\\b"
    done
    while (( changed )); do
        changed=0
        deps=$(cat "$target"/*.d "${objects[@]/%.o/.d}" 2> /dev/null)
        for module in "${split[@]}"; do
            [[ -z ${linked[$module]:-} && $deps == *"src/$module/_.h"* ]] || continue
            linked[$module]=1
            changed=1
            name=$module
            [[ $name == _ ]] && name=core
            folder=$cache
            unit_flags="$shared_flags -Isrc"
            if [[ -n ${for_target[$module]:-} ]]; then
                folder=$target
                unit_flags="$flags -Isrc"
            fi
            compile_object "$cache/units/$name.c" "$folder" "$name" "$unit_flags" || return 1
            objects+=("$folder/$name.o")
        done
    done
    for source in "${objects[@]}"; do
        if [[ $source -nt $engine ]]; then relink=1; fi
    done
    for lib in $libs; do
        if [[ -f $lib && $lib -nt $engine ]]; then relink=1; fi
    done
    if [[ ! -f $engine || $relink == 1 ]]; then
        echo "+ Linking [$engine]"
        local suffix=""
        [[ ${output_extension} == "exe" ]] && suffix=".exe"
        # it finds them beside it, and they find the engine's functions in it
        if (( ${#game_libraries[@]} )); then
            library_flags=(-rdynamic '-Wl,-rpath,$ORIGIN' -L"$target")
            for library in "${game_libraries[@]}"; do
                library=${library##*/lib}
                library_flags+=("-l${library%.so}")
            done
        fi
        $compiler $flags "${objects[@]}" -o "$engine.$$${suffix}" "${library_flags[@]}" $libs
        mv "$engine.$$${suffix}" "$engine"
    fi
)
