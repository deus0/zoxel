#!/usr/bin/env bash
# the machine the scripts run on, and helpers that work the same on each
#   source bsh/devops/host.sh
# host_os: linux or windows (git bash / msys). git bash has no zip, and its tar has no zstd, so the helpers use
#   windows' own tar there (bsdtar: reads zstd, writes zips)

is_windows_host() {
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*) return 0 ;;
        *) return 1 ;;
    esac
}

host_os="linux"
is_windows_host && host_os="windows"

# what a program built for this machine ends in
host_exe=""
is_windows_host && host_exe=".exe"

# the compiler for programs the scripts themselves run: HOST_CC, else the first one here (winlibs has gcc and no cc)
host_cc() {
    local name
    for name in ${HOST_CC:+"${HOST_CC}"} cc gcc clang; do
        if command -v "${name}" > /dev/null 2>&1; then
            echo "${name}"
            return 0
        fi
    done
    echo "ERROR: no c compiler found (cc, gcc or clang), or set HOST_CC" >&2
    return 1
}

# link_folder <target, from the link's folder> <link>: a symlink, on windows a junction (no admin or developer mode),
#   as git bash's own ln -s copies a folder there. it deletes nothing: an old copy in the link's place is set aside
link_folder() {
    local target="$1" link="$2"
    if [[ -d "${link}" && ! -L "${link}" ]]; then
        if [[ -e "${link}.copied" ]]; then
            echo "ERROR: [${link}] is a folder where a link goes, and [${link}.copied] is there already" >&2
            return 1
        fi
        echo "+ Setting aside the copied folder [${link}] as [${link}.copied]"
        mv "${link}" "${link}.copied"
    fi
    if [[ ${host_os} != "windows" ]]; then
        ln -sfn "${target}" "${link}"
        return
    fi
    target="$(cd "$(dirname "${link}")" && realpath "${target}")"
    if [[ -L "${link}" ]]; then
        [[ "$(realpath -m "${link}")" == "${target}" ]] && return 0
        echo "ERROR: [${link}] links to [$(readlink "${link}")] instead of [${target}], remove that link" >&2
        return 1
    fi
    MSYS2_ARG_CONV_EXCL='*' cmd.exe /d /c mklink /J "$(cygpath -w "$(dirname "${link}")")\\$(basename "${link}")" \
        "$(cygpath -w "${target}")" > /dev/null
}

windows_tar() {
    "$(cygpath -u "${SYSTEMROOT}")/System32/tar.exe" "$@"
}

# extract_zst <archive> <into> [paths in it]
extract_zst() {
    local archive="$1" into="$2"
    shift 2
    if [[ ${host_os} == "windows" ]]; then
        windows_tar -xf "${archive}" -C "${into}" "$@"
    else
        tar --zstd -xf "${archive}" -C "${into}" "$@"
    fi
}

# zip_folders <zip> <folder> <what in it> [<folder> <what in it>]...
#   each pair is zipped from inside its folder, so paths in the zip start at <what in it>
zip_folders() {
    local zip="$1"
    shift
    if [[ ${host_os} == "windows" ]]; then
        # bsdtar can't append to a zip, so one call. each -C is absolute: bsdtar takes a relative one from the last
        local args=()
        while [[ $# -ge 2 ]]; do
            args+=(-C "$(cygpath -w "$(realpath "$1")")" "$2")
            shift 2
        done
        windows_tar -a -L -cf "$(cygpath -w "$(realpath -m "${zip}")")" "${args[@]}"
    else
        local zip_path
        zip_path="$(realpath -m "${zip}")"
        while [[ $# -ge 2 ]]; do
            (cd "$1" && zip -q -r "${zip_path}" "$2")
            shift 2
        done
    fi
}
