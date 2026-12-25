#!/usr/bin/env bash
# CI's packages (.github/workflows/build.yml, every job): apt's update and install, each stopped after 5 minutes and tried
#  again, 3 times in all (a download at a trickle held a job for 1h44m, 2026-12-22)
#  - in the ubuntu containers (root) azure's mirror first, github's runners are in azure (archive.ubuntu.com went down on
#    2026-11-29); a second try goes back to archive.ubuntu.com. Arm's ports.ubuntu.com is kept
#  - zox_apt_cache=<folder>: the downloads kept there, for a cache between runs (.forgejo/workflows/build.yml)
#  - arm packages asked for on x64 (deps.sh --arm-cross): arm64 added, from ports.ubuntu.com, the rest kept to amd64
#  - bash bsh/devops/ci_packages.sh <packages..>
set -euo pipefail
sources=/etc/apt/sources.list.d/ubuntu.sources
sudo=()
(( EUID )) && sudo=(sudo)
mirrored=0
keep=()
if [[ -n ${zox_apt_cache:-} ]]; then
    mkdir -p "$zox_apt_cache/partial"
    keep=(-o "Dir::Cache::archives=$(realpath "$zox_apt_cache")" -o APT::Keep-Downloaded-Packages=true)
fi
if (( ! EUID )) && [[ -f $sources && ${GITHUB_SERVER_URL:-https://github.com} == https://github.com ]]; then
    sed -i 's#http://\(archive\|security\).ubuntu.com#http://azure.archive.ubuntu.com#g' "$sources"
    mirrored=1
fi

if [[ " $* " == *":arm64 "* && $(dpkg --print-architecture) == amd64 ]]; then
    "${sudo[@]}" dpkg --add-architecture arm64
    grep -q "^Architectures:" "$sources" || "${sudo[@]}" sed -i "s/^Types: deb$/Types: deb\nArchitectures: amd64/" "$sources"
    . /etc/os-release
    "${sudo[@]}" tee /etc/apt/sources.list.d/arm64.sources > /dev/null <<EOF
Types: deb
URIs: http://ports.ubuntu.com/ubuntu-ports
Suites: ${VERSION_CODENAME} ${VERSION_CODENAME}-updates ${VERSION_CODENAME}-security
Components: main restricted universe multiverse
Architectures: arm64
Signed-By: /usr/share/keyrings/ubuntu-archive-keyring.gpg
EOF
fi

apt_try() {
    local n
    for n in 1 2 3; do
        echo "[ci_packages] apt-get $1, try $n"
        "${sudo[@]}" timeout --kill-after=20 300 apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=20 "${keep[@]}" "$@" && return 0
        # a stopped install left half done
        "${sudo[@]}" dpkg --configure -a || true
        if (( mirrored )); then
            sed -i 's#http://azure.archive.ubuntu.com#http://archive.ubuntu.com#g' "$sources"
            "${sudo[@]}" timeout --kill-after=20 300 apt-get update || true
        fi
    done
    echo "[ci_packages] apt-get $1 failed 3 times"
    return 1
}

apt_try update
apt_try install -y "$@"
