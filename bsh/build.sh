#!/usr/bin/env bash
set -euo pipefail

# NOTE: Converts the shell flags into flags for our game code
source bsh/devops/get-compiler.sh
# host_os, and archive helpers that work on each host
source bsh/devops/host.sh
# windows host: installs the toolchain if missing (winget), puts it on the PATH
source bsh/devops/deps_windows.sh

# Check Flecs files
if [[ ! -f "inc/flecs/flecs.h" || ! -f "inc/flecs/flecs.c" ]]; then
    echo "Error: Flecs files missing from inc/flecs/"
    echo "  - Call bsh/devops/flecs.sh"
    exit 1
fi

# Create our bin folder
mkdir -p "bin"

# settings
game_name="zoxel"
os="linux"
on_arc=$(uname -m)
if [[ ${on_arc} == "aarch64" ]]; then
    on_arc="arm"
elif [[ ${on_arc} == "x86_64" ]]; then
    on_arc="x64"
fi
arc="${on_arc}"         # x64 or arm
# compiler="gcc"
cflags="-std=gnu99 -fPIC"
dflags="-Dflecssource"
debug="1"                   # dev builds by default, --release for an optimised one (players, packages)
is_safety_checks="1"    # lets stay safe for now
is_profiler="0"         # https://www.flecs.dev/explorer/?host=localhost
is_fast_dev="0"         # -O3
is_dev_memory="0"
is_dev_syntax="0"
is_build_check="0"      # compile and link without optimization or staging
is_fonts="0"             # --fonts: freetype font converter (bsh/tools/convert.sh --fonts), not for game builds
is_run="0"
logs="0"
verbose="0"
package="0"
server="0"
is_mesa="0"
docker="0"
is_time_systems="0"

# Libs
libs="-lpthread"            # shared
is_static="1"
graphics_lib="vulkan"       # headless, opengl or vulkan (vulkan the flagship, --opengl the fallback)
window_lib="sdl"            # sdl, glut
is_sdl3="1"                 # sdl2, sdl3
is_glew="0"
is_desktop_gl="1"           # Use GL libs instead of EGL on desktop
native="0"                  # Fastest

# Paths
sources="src/main.c inc/flecs/flecs.c"
includes="-Iinc/flecs"
output_folder="bin"
package_path="zip"
output_extension="bin"

# Parse our Arguments #

# if not a -- we set our game name
if [[ $# -gt 0 && ${1} != --* ]]; then
    game_name="$1"
fi

# Platform, a windows host builds for windows unless told --linux
os="${host_os}"
[[ " $* " == *" --linux "* ]] && os="linux"
[[ " $* " == *" --windows "* ]] && os="windows"

# Architecture
[[ " $* " == *" --x64 "* ]] && arc="x64"
[[ " $* " == *" --arm "* ]] && arc="arm"
[[ " $* " == *" --native "* ]] && native="1"

# Libraries
[[ " $* " == *" --system "* ]] && is_static="0"
[[ " $* " == *" --static "* ]] && is_static="1"
[[ " $* " == *" --package "* ]] && package="1"

# window_lib
[[ " $* " == *" --headless "* ]] && window_lib="headless"
[[ " $* " == *" --sdl "* ]] && window_lib="sdl"
[[ " $* " == *" --glut "* ]] && window_lib="glut"
[[ " $* " == *" --sdl2 "* ]] && is_sdl3="0"
[[ " $* " == *" --sdl3 "* ]] && is_sdl3="1"

# Graphics Library
[[ " $* " == *" --headless "* ]] && graphics_lib="headless"
[[ " $* " == *" --opengl "* ]] && graphics_lib="opengl"
[[ " $* " == *" --vulkan "* ]] && graphics_lib="vulkan"

# Misc
[[ " $* " == *" --debug "* ]] && debug="1"
[[ " $* " == *" --fast_dev "* ]] && is_fast_dev="1"
[[ " $* " == *" --memory "* ]] && is_dev_memory="1"
[[ " $* " == *" --syntax "* ]] && is_dev_syntax="1"
[[ " $* " == *" --check "* ]] && is_build_check="1"
[[ " $* " == *" --fonts "* ]] && is_fonts="1"
[[ " $* " == *" --release "* ]] && debug="0"
[[ " $* " == *" --run "* ]] && is_run="1"
[[ " $* " == *" --nologs "* ]] && logs="0"
[[ " $* " == *" --logs "* ]] && logs="1"
[[ " $* " == *" --untimed "* ]] && is_time_systems="0"
[[ " $* " == *" --timings "* ]] && is_time_systems="1"
[[ " $* " == *" --profiler "* ]] && is_profiler="1"
[[ " $* " == *" --verbose "* ]] && verbose="1"
[[ " $* " == *" --server "* ]] && server="1"
[[ " $* " == *" --mesa "* ]] && is_mesa="1"
[[ " $* " == *" --docker "* ]] && docker="1"
# --libraries: each of the game's sub modules a library beside the program, loaded as it starts (doc/plans/dynamic_modules.md)
libraries=0
[[ " $* " == *" --libraries "* ]] && libraries=1


# Change based on Parsed Args #

module_name=""
for ((i=1; i <= $#; i++)); do
    if [[ ${!i} == --module ]]; then
        ((++i))
        module_name=${!i-}
        [[ $module_name == octrees ]] && module_name=collections
        if [[ ! $module_name =~ ^[a-zA-Z_][a-zA-Z_0-9]*$ || ! -f src/$module_name/_.c ]]; then
            echo "Expected --module <source module name>" >&2
            exit 2
        fi
    fi
done
if [[ -n $module_name ]]; then
    if [[ " $* " != *" --opengl "* && " $* " != *" --vulkan "* ]]; then
        graphics_lib=headless
        window_lib=headless
    fi
    target_name="module_$module_name"
    sources="src/module_main.c inc/flecs/flecs.c"
    dflags+=" -Dzox_module_universe=$module_name"
else
    target_name=$game_name
    dflags+=" -Dzox_game=${game_name}"
fi
bin_filename="${target_name}"
# --nonet: without the game's net code (each module's net/ sub module), networking itself stays
[[ " $* " == *" --nonet "* ]] && dflags+=" -Dzox_disable_net" && echo "+ Added [zox_disable_net]"

if [[ "${os}" == "linux" ]]; then
    output_extension="bin"
elif [[ "${os}" == "windows" ]]; then
    output_extension="exe"
fi

[[ "${graphics_lib}" == "headless" ]] && bin_filename="${bin_filename}-headless"
[[ "${debug}" == "1" ]] && bin_filename="${bin_filename}-dev"

bin_folder="${output_folder}/${target_name}_${os}_${arc}_${graphics_lib}_${window_lib}"
[[ "${window_lib}" == "headless" ]] && bin_folder="${bin_folder}_headless"
[[ "${debug}" == "1" ]] && bin_folder="${bin_folder}_dev"

if [[ -n $module_name ]]; then
    bin_folder="${output_folder}/${target_name}_${os}_${arc}"
    bin_filename=$target_name
    if [[ $debug == 1 ]]; then bin_folder+="_dev"; fi
fi

# --out <name>: builds to bin/<name>/<name>.bin, i.e. a release build while tests run the dev build; a path
#   (--out tst/bin/<name>) to that folder
out_name=""
prev_arg=""
for arg in "$@"; do
    [[ "${prev_arg}" == "--out" ]] && out_name="${arg}"
    prev_arg="${arg}"
done
if [[ "${out_name}" == */* ]]; then
    # a path (tst/bin/<name>, the tests' builds): its folder, the binary named for its last part
    bin_folder="${out_name}"
    bin_filename="${out_name##*/}"
elif [[ -n "${out_name}" ]]; then
    bin_folder="${output_folder}/${out_name}"
    bin_filename="${out_name}"
elif [[ ${is_build_check} == "1" ]]; then
    bin_folder="${bin_folder}_check"
fi
bin_path="${bin_folder}/${bin_filename}.${output_extension}"
# the root from the build's folder, for its links (../.. under bin/, ../../.. under tst/bin/)
up="$(realpath -m --relative-to="${bin_folder}" .)"

# Set our compiler variables #
compiler="$(get_compiler "$on_arc" "$arc" "$os")"
# zox_ccache=1: objects compiled through ccache, shared between checkouts (worktrees) by their contents (the obj/
#  cache is by file times, so a fresh checkout rebuilds every module); the obj/ key keeps the bare compiler
compile_launcher=""
if [[ ${zox_ccache:-0} == 1 ]] && command -v ccache > /dev/null; then
    compile_launcher="ccache"
fi

if [[ "${os}" == "linux" ]]; then
    dflags+=" -Dzox_linux"
    libs+=" -lm -ldl"
elif [[ "${os}" == "windows" ]]; then
    [[ ${graphics_lib} == "opengl" ]] && is_glew="1"   # gl only: vulkan builds have no glew
    # compiler="x86_64-w64-mingw32-gcc"
    dflags+=" -Dzox_windows"
    # libs+=" -lws2_32 -ldbghelp"
    libs="-Wl,--push-state,-Bstatic,-lwinpthread,--pop-state -lws2_32 -ldbghelp"
    # a windowed program (no console window opening beside the game), unless it logs: debug and --logs builds keep
    #   theirs, it's where zox_log goes run from the explorer
    if [[ ${debug} == "0" && ${logs} == "0" ]]; then
        libs+=" -mwindows"
    fi
    is_windows_host && install_windows_deps
    if ! command -v x86_64-w64-mingw32-gcc >/dev/null 2>&1; then
        echo "ERROR: MinGW x64 toolchain is required for Windows builds."
        echo "Missing: x86_64-w64-mingw32-gcc"
        exit 1
    fi
    if ! command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
        echo "ERROR: MinGW x64 toolchain is required for Windows builds."
        echo "Missing: x86_64-w64-mingw32-g++"
        echo "Apt: sudo apt install g++-mingw-w64-x86-64"
        exit 1
    fi
    if [[ "${arc}" != "x64" ]]; then
        echo "ERROR: Windows builds currently support x64 only."
        exit 1
    fi
fi


if [[ ${arc} == "arm" ]]; then
    echo "+ [Arm] Enabled [gles]"
    is_desktop_gl="0"
    # from x64: arm's libraries (bsh/deps.sh --arm-cross), not this machine's
    [[ ${on_arc} != "arm" ]] && export PKG_CONFIG_LIBDIR="/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig"
fi

if [[ ${debug} == "1" ]]; then
    echo "+ Added [zox_debug]"
    dflags+=" -Dzox_debug"
    # tests (bsh/tst.sh), left out of release builds
    dflags+=" -Dzox_tests"
    # cflags="-O2 -g -Dzox_debug"
    # cflags="-fPIC -g3 -Dzox_debug" #  -O0
    # For Regular Runs
    if [[ ${is_fast_dev} == "1" ]]; then
        echo "+ Added [fast_debug]"
        cflags+=" -O3 -g"
    elif [[ ${is_dev_memory} == "1" ]]; then
        echo "+ Added [memory_checks]"
        cflags+=" -O0 -g3"
        cflags+=" -Wall -Wextra -ggdb3"
        cflags+=" -fno-omit-frame-pointer"
        cflags+=" -fsanitize=address,undefined"
    elif [[ ${is_dev_syntax} == "1" ]]; then
        cflags+=" -fsyntax-only -fmax-errors=1"
    else
        cflags+=" -O0 -g3"
        cflags+=" -Wall -ggdb3"
    fi
else
    cflags+=" -DNDEBUG"
    if [[ ${is_build_check} == "1" ]]; then
        cflags+=" -O0"
    else
        cflags+=" -O3 -flto=auto"
    fi
fi

if [[ ${native} == "1" ]]; then
    cflags+=" -march=native"
fi

if [[ ${is_profiler} == "1" ]]; then
    echo "+ Added [flecs_profiler]"
    dflags+=" -Dflecs_profiler"
fi

if [[ ${is_safety_checks} == "1" ]]; then
    echo "+ Added [zox_safety_checks]"
    dflags+=" -Dzox_safety_checks"
fi

if [[ ${logs} == "1" ]]; then
    echo "+ Added [zox_logs]"
    dflags+=" -Dzox_logs"
fi

if [[ ${is_time_systems} == "1" ]]; then
    echo "+ Added [zox_time_systems]"
    dflags+=" -Dzox_time_systems"
fi

if [[ ${verbose} == "1"  ]]; then
    echo "+ Added [zox_verbose]"
    dflags+=" -Dzox_verbose"
fi

if [[ ${graphics_lib} == "headless" ]]; then
    echo "+ Added [zox_headless]"
    dflags+=" -Dzox_headless"
fi

if [[ ${server} == "1" ]]; then
    echo "+ Added [zox_server]"
    dflags+=" -Dzox_server"
fi

if [[ ${graphics_lib} == "opengl" ]]; then
    echo "+ Added [zox_opengl]"
    dflags+=" -Dzox_opengl"
fi

if [[ ${graphics_lib} == "vulkan" ]]; then
    echo "+ Added [zox_vulkan]"
    dflags+=" -Dzox_vulkan"
fi

if [[ ${window_lib} == "sdl" ]]; then
    echo "+ Added [zox_sdl]"
    dflags+=" -Dzox_sdl"
fi

# Construct our Librarys
library="lib/${os}_${arc}"
sdl_include=""
sdl_library=""
sdl_runtime=""

[[ "${docker}" == "1" ]] && library="${library}_docker"

if [[ "${is_sdl3}" == "1" ]]; then
    sdl_include="-Iext/sdl3/include"
    if [[ "${os}" == "windows" ]]; then
        sdl_library="${library}/SDL3.dll"
        sdl_runtime="${sdl_library}"
    else
        sdl_library="${library}/libSDL3.so"
        sdl_runtime="${library}/libSDL3.so.0"
    fi
else
    sdl_include="-Iext/sdl2/include"
    if [[ "${os}" == "windows" ]]; then
        sdl_library="${library}/SDL2.dll"
        sdl_runtime="${sdl_library}"
    else
        sdl_library="${library}/libSDL2.so"
        sdl_runtime="${sdl_library}.0"
    fi
fi

# Bind our Libraries

if [[ ${is_glew} == "1" ]]; then
    echo "+ Added [glew]"
    sources+=" ext/glew/src/glew.c"
    dflags+=" -DGLEW_STATIC"
    includes+=" -Iext/glew/include"
fi

if [[ ${graphics_lib} == "opengl" ]]; then
    if [[ ${os} == "windows" ]]; then
        libs+=" -lopengl32"
    elif [[ ${is_desktop_gl} == "1" ]]; then
        # Special case when compiling from arm to x64
        if [[ ${arc} == "x64" && ${on_arc} == "arm" ]]; then
            libs+=" -lEGL -lGLESv2"
        else
            libs+=" -lGL"
        fi
    else
        libs+=" -lEGL -lGLESv2"
    fi
fi

# vulkan: the loader and shaderc (shaders compiled at load, doc/features/vulkan.md); windows' loader is vulkan-1
#  - shaderc static if its combined archive holds glslang too (a self built one); arch's and ubuntu's lean on the
#    system's glslang and spirv-tools, so theirs is shared (pkg-config names it: arch shaderc_shared, ubuntu shaderc),
#    and a --package zip carries it beside the binary (below)
if [[ ${graphics_lib} == "vulkan" ]]; then
    shaderc_static="$(${compiler} -print-file-name=libshaderc_combined.a)"
    if [[ ${os} == "windows" ]]; then
        includes+=" -Iext/vulkan_windows/mingw64/include"
        libs+=" -Lext/vulkan_windows/mingw64/lib -lvulkan-1 -lshaderc_shared"
    elif [[ -f "${shaderc_static}" ]] && nm --defined-only "${shaderc_static}" 2> /dev/null | grep -q 'InitializeProcess'; then
        libs+=" -lvulkan ${shaderc_static} -lstdc++"
    else
        libs+=" -lvulkan $(pkg-config --libs shaderc 2> /dev/null || echo -lshaderc_shared)"
    fi
fi

if [[ ${window_lib} == "sdl" ]]; then
    # libs+=" -L${library}" # static libs for build
    # audio is sdl's own, mixed in the engine (src/sounds/mix), no sdl_mixer
    if [[ "${is_sdl3}" == "1" ]]; then
        echo "+ Added [zox_sdl3]"
        dflags+=" -Dzox_sdl3"
    fi
    if [[ ${is_static} == "1" ]]; then
        libs+=" ${sdl_library}"
        includes+=" ${sdl_include}"
    else
        echo "+ Using Systems SDL"
        if [[ ${is_sdl3} == "1" ]]; then
            libs+=" -lSDL3"
        else
            libs+=" -lSDL2"
        fi
    fi
fi

echo "Chosen Arc [${arc}] - Running on [${on_arc}]"

# Ready our Libs
if [[ ${is_static} == "1" ]]; then
    # Make use local lib files during runtime
    if [[ "${os}" == "linux" ]]; then
        libs+=" -Wl,-rpath,\$ORIGIN"
    fi
fi

if [[ "${window_lib}" == "sdl" && ${is_static} == "1" ]]; then
    echo ""
    echo "--------------------------------------------"
    lib_args=""
    [[ ${is_sdl3} == "0" ]] && lib_args+=" --sdl2"
    [[ ${is_sdl3} == "1" ]] && lib_args+=" --sdl3"
    [[ ${docker} == "1" ]] && lib_args+=" --docker"
    [[ ${is_mesa} == "1" ]] && lib_args+=" --mesa"
    [[ ${is_glew} == "1" ]] && lib_args+=" --glew"
    [[ ${os} == "windows" && ${graphics_lib} == "vulkan" ]] && lib_args+=" --vulkan-windows"
    bsh/devops/libs-download.sh ${lib_args}
    echo "--------------------------------------------"
    bsh/devops/libs-compile.sh ${os} --${arc} ${lib_args}
    echo "--------------------------------------------"
    echo ""
fi

clear 2>/dev/null || true
echo ""
echo "============================================================"
echo "                         Z O X E L"
echo "                    Universal Build System"
echo "------------------------------------------------------------"
if [[ -n $module_name ]]; then
    echo "  Module   : $module_name"
else
    echo "  Game     : $game_name"
fi
echo "  Platform : ${os}"
echo "  Arch     : ${arc}"
echo "  Graphics : ${graphics_lib}"
echo "  Window   : ${window_lib}"
[[ $window_lib != sdl ]] || echo "  SDL      : $(if [[ ${is_sdl3} == "1" ]]; then echo "SDL3"; else echo "SDL2"; fi)"
echo "  Build    : $(if [[ ${debug} == "1" ]]; then echo "Debug"; else echo "Release"; fi)"
echo "  Compiler : ${compiler}"

[[ ${is_run} == "1" ]] && echo "  Run      : enabled"
[[ ${logs} == "1" ]] && echo "  Logs     : enabled"
[[ ${docker} == "1" ]] && echo "  Docker   : enabled"
[[ ${is_profiler} == "1" ]] && echo "  Profiler : enabled"
[[ ${is_time_systems} == "1" ]] && echo "  Timed    : enabled"
[[ ${is_fast_dev} == "1" ]] && echo "  FastDev  : enabled"

echo "============================================================"
echo ""

if [[ ${libraries} == 1 && ( ${os} != linux || ${debug} != 1 || -n ${module_name} ) ]]; then
    echo "!! --libraries is for a game's debug build on linux"
    exit 1
fi
source bsh/devops/objects.sh

build_engine() {
    if [[ ${is_dev_syntax} == 1 && -z $module_name ]]; then
        ${compiler} ${cflags} ${sources} ${includes} ${dflags}
        return
    fi
    local flags="${cflags} ${includes} ${dflags} -I."
    # split modules and flecs don't read the target's defines: their objects are shared by every target
    local shared_flags
    shared_flags=$(sed -E 's/ -D(zox_module_universe|zox_game)=[^ ]*//g' <<< "$flags")
    local key
    # the build's own scripts in the key too: a change to how objects are made starts a fresh cache, never a mix
    key=$({ printf '%s\n' "${compiler}" "${shared_flags}" "${libs}"; cat bsh/devops/objects.sh bsh/devops/header.c bsh/devops/headers.sh bsh/devops/module_deps.sh; } | sha256sum)
    local cache="obj/${key%% *}"
    # used now, then the ones no build used for days go (bsh/devops/clear_cache.sh)
    mkdir -p "$cache" && touch "$cache/used"
    # a test build's program too
    if [[ ${bin_folder} == tst/bin/* ]]; then mkdir -p "${bin_folder}" && touch "${bin_folder}/used"; fi
    bash bsh/devops/clear_cache.sh
    local target="$cache/${target_name}"
    if [[ -n $module_name ]]; then
        mkdir -p "$target"
        local generated
        generated=$(mktemp "$target/${module_name}.XXXXXX")
        if ! bash bsh/devops/module_deps.sh --universe "$module_name" > "$generated"; then
            rm -f "$generated"
            return 1
        fi
        if cmp -s "$generated" "$target/${module_name}.h"; then
            rm "$generated"
        else
            mv "$generated" "$target/${module_name}.h"
        fi
        flags+=" -Isrc -I$target"
    fi
    bash bsh/devops/headers.sh
    if [[ $is_dev_syntax == 1 ]]; then
        $compiler $flags -Isrc $sources $(write_split_units "$cache/units")
        return
    fi
    # the windows program's icon (bsh/android/icons.sh), linked in with the libs: after the key, they're shared by every game
    local libs="${libs}"
    if [[ ${os} == "windows" && -z $module_name && -f "gam/${game_name}/icon.ico" ]]; then
        mkdir -p "$target"
        if [[ ! "$target/icon.res.o" -nt "gam/${game_name}/icon.ico" ]]; then
            # winlibs has it without the prefix
            local windres=x86_64-w64-mingw32-windres
            command -v "$windres" > /dev/null 2>&1 || windres=windres
            echo "1 ICON \"gam/${game_name}/icon.ico\"" | "$windres" -o "$target/icon.res.o"
        fi
        libs+=" $target/icon.res.o"
    fi
    # another program from the same objects
    local engine_name=engine library
    [[ ${libraries} == 0 ]] || engine_name=engine_libraries
    compile_engine_objects
    # beside it, none left from another build of it
    for library in "${bin_folder}"/libgame_*.so; do [[ ! -f ${library} ]] || unlink "${library}"; done
    if [[ ${libraries} == 1 ]]; then
        for library in $(game_modules "$game_name"); do cp "${target}/libgame_${library}.so" "${bin_folder}/"; done
    fi
    local staged="${bin_path}.tmp.$$"
    cp "${target}/${engine_name}" "${staged}"
    mv "${staged}" "${bin_path}"
}

# Probe the real module boundary using the selected game's compiler and flags.
if [[ " $* " == *" --check-modules "* ]]; then
    bash bsh/devops/headers.sh
    status=0
    for unit in $(write_split_units obj/units); do
        if ${compiler} ${cflags} ${includes} ${dflags} ${zox_extra_dflags-} -Isrc -fmax-errors=1 -c "$unit" -o /dev/null; then
            echo "+ Standalone compile passed [$unit]"
        else
            echo "!! Standalone compile failed [$unit]" >&2
            status=1
        fi
    done
    exit "$status"
fi

# Build checks need only the executable to verify linking.
if [[ ${is_build_check} == "1" || -n $module_name ]]; then
    mkdir -p "${bin_folder}"
    if [[ -n $module_name ]]; then
        link_folder "${up}/res" "${bin_folder}/res"
        if [[ ${window_lib} == sdl && ${is_static} == 1 ]]; then
            ln -sfn "${up}/${sdl_runtime}" "${bin_folder}/$(basename "${sdl_runtime}")"
        fi
        if [[ ${os} == "windows" && ${graphics_lib} == "vulkan" ]]; then
            ln -sfn "${up}/ext/vulkan_windows/mingw64/bin/libshaderc_shared.dll" "${bin_folder}/libshaderc_shared.dll"
        fi
    fi
    dflags+=" ${zox_extra_dflags-}"
    build_engine
    echo "+ Completed Build [${bin_path}]"
    if [[ $is_run == 1 && $is_dev_syntax == 0 ]]; then "$bin_path"; fi
    exit 0
fi

# Setup our build folder
mkdir -p "${bin_folder}"
# Link our resources
link_folder "${up}/res" "${bin_folder}/res"
# Link our libraries
if [[ "${window_lib}" == "sdl" && "${is_static}" == "1" ]]; then
    ln -sfn "${up}/${sdl_runtime}" \
        "${bin_folder}/$(basename "${sdl_runtime}")"
fi
# windows vulkan: shaderc's dll beside the exe (vulkan-1.dll is windows', with its drivers)
if [[ ${os} == "windows" && ${graphics_lib} == "vulkan" ]]; then
    ln -sfn "${up}/ext/vulkan_windows/mingw64/bin/libshaderc_shared.dll" "${bin_folder}/libshaderc_shared.dll"
fi

# font converter: reads raw/fonts ttfs with freetype, saves res/fonts .zox (bsh/tools/convert.sh --fonts)
if [[ ${is_fonts} == "1" ]]; then
    echo "+ Added [font converter] (freetype)"
    dflags+=" -Dzox_lib_ttf -Dconvert_fonts"
    cflags+=" $(pkg-config --cflags freetype2)"
    libs+=" $(pkg-config --libs freetype2)"
fi

# extra defines from the environment
dflags+=" ${zox_extra_dflags-}"
build_engine
echo "+ Completed Build [${bin_path}]"

# link to bin
# TODO: Check if on host platform here - dont if cross compiling
[[ "${out_name}" != */* ]] && ln -sfn "${bin_folder#${output_folder}/}/$(basename "${bin_path}")" \
    "${output_folder}/${bin_filename}.${output_extension}"
# windows loads dlls from beside the program it was told to run, so bin/ needs them too
if [[ ${os} == "windows" && "${out_name}" != */* ]]; then
    for dll in "${bin_folder}"/*.dll; do
        if [[ -f "${dll}" ]]; then cp -u "${dll}" "${output_folder}/"; fi
    done
fi

# the paths of a program's shared libraries; ldd can't run another machine's, there each one's own list is followed
shared_libs() {
    if [[ ${arc} == "${on_arc}" ]]; then
        ldd "$1" | awk '$3 ~ /^\// { print $3 }'
        return
    fi
    local name path
    for name in $(readelf -d "$1" | sed -n 's/.*(NEEDED).*\[\(.*\)\].*/\1/p'); do
        path="$(${compiler} -print-file-name="${name}")"
        [[ ${path} == /* && ${name} != libc.so* && ${name} != ld-linux* ]] || continue
        echo "${path}"
        shared_libs "${path}"
    done
}

# ---- Packaging ----
if [[ ${package} == "1" ]]; then
    mkdir -p ${package_path}
    date_str=$(date +%Y_%m_%d)
    zip_name="${package_path}/${game_name}_${os}_${arc}_${graphics_lib}_${window_lib}"
    [[ ${window_lib} == "headless" ]] && zip_name="${zip_name}_headless"
    [[ ${debug} == "1" ]] && zip_name="${zip_name}_dev"
    zip_name="${zip_name}_${date_str}.zip"

    echo ""
    echo "> Packaging"
    echo "  - Zip [${zip_name}]"
    echo "  - Lib [${library}]"

    rm -f ${zip_name}

    # vulkan: shaderc and what it needs (glslang, spirv-tools) beside the binary (it looks there, rpath $ORIGIN);
    #  vulkan's loader is the system's, with its drivers
    if [[ ${graphics_lib} == "vulkan" && ${os} == "linux" ]]; then
        shared_libs "${bin_path}" | awk '/shaderc|glslang|SPIRV/' | sort -u | while read -r shared; do
            [[ -f "${shared}" ]] && cp -L "${shared}" "${bin_folder}/" && echo "  - Lib [$(basename "${shared}")]"
        done
    fi

    zip_sources=("${bin_folder}" .)
    if [[ -d "gam/${game_name}/res" ]]; then
        echo "> Using Game Resources [gam/${game_name}/res]"
        zip_sources+=("gam/${game_name}" res)
    fi
    zip_folders "${zip_name}" "${zip_sources[@]}"

    #zip -j "${zip_name}" "${bin_path}"
    #zip -q -r "${zip_name}" res

    #if [[ -d "gam/${game_name}/res" ]]; then
    #    echo "> Using Game Resources [gam/${game_name}/res]"
    #    (
    #        cd "gam/${game_name}"
    #        zip -q -r "${OLDPWD}/${zip_name}" res
    #    )
    #fi

    #if [[ ${window_lib} == "sdl" ]]; then
    #    if [[ "${is_static}" == "1" ]]; then
    #        zip -j "${zip_name}" "${sdl_runtime}"
    #    fi
    #fi
    echo "+ Completed Zipping"
fi

# Run
if [[ "${is_run}" == "1" ]]; then
    echo "Running Game [${bin_path}]"
    ./"${bin_path}"
fi
