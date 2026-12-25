#!/usr/bin/env bash
# Installs a package with the system's own package manager, sourced by the scripts that need one
#   zox_install_package <apt> <pacman> <dnf> <zypper> [winget id] [brew]: its name in each
#   zox_require_command <command> <what for> <the same names>: 0 if it's there; asks before installing it if not, 1 if it
#     still isn't. With no terminal to answer in it never installs

zox_as_root() {
    if [[ ${EUID} -eq 0 ]]; then
        "$@"
    else
        sudo "$@"
    fi
}

zox_install_package() {
    local apt_package="$1" pacman_package="$2" dnf_package="$3" zypper_package="$4" winget_id="${5:-}" brew_package="${6:-}"
    # windows' own first: an msys2 terminal has a pacman too, its packages aren't windows'
    if [[ -n ${winget_id} && $(uname -s) =~ ^(MINGW|MSYS|CYGWIN) ]] && command -v winget > /dev/null 2>&1; then
        winget install --exact --id "${winget_id}" --silent --accept-source-agreements --accept-package-agreements
    elif command -v apt-get > /dev/null 2>&1; then
        zox_as_root apt-get update
        zox_as_root apt-get install -y "${apt_package}"
    elif command -v pacman > /dev/null 2>&1; then
        zox_as_root pacman -S --needed "${pacman_package}"
    elif command -v dnf > /dev/null 2>&1; then
        zox_as_root dnf install -y "${dnf_package}"
    elif command -v yum > /dev/null 2>&1; then
        zox_as_root yum install -y "${dnf_package}"
    elif command -v zypper > /dev/null 2>&1; then
        zox_as_root zypper --non-interactive install "${zypper_package}"
    elif [[ -n ${brew_package} ]] && command -v brew > /dev/null 2>&1; then
        brew install "${brew_package}"
    else
        echo "ERROR: no supported package manager (apt-get, pacman, dnf, yum, zypper, winget or brew)." >&2
        return 1
    fi
}

zox_require_command() {
    local command="$1" why="$2" answer=""
    shift 2
    command -v "${command}" > /dev/null 2>&1 && return 0
    if [[ ! -t 0 ]]; then
        echo "!! ${command} is required ${why}, it isn't installed" >&2
        return 1
    fi
    read -rp "${command} is required ${why}, would you like to install it? [y] [n] " answer
    [[ ${answer} == [yY]* ]] || return 1
    zox_install_package "$@" || return 1
    hash -r
    if ! command -v "${command}" > /dev/null 2>&1; then
        echo "!! ${command} is installed but not found, open a new terminal" >&2
        return 1
    fi
}
