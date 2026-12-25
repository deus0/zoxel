#!/usr/bin/env bash
# Compile and link each supported desktop target with the available toolchains, and the host's make run build
#   (--logs --timings: each system timed, macros the others leave out)
cd "$(dirname "$0")/../.." || exit 2
source bsh/devops/host.sh
source bsh/devops/get-compiler.sh
failed=0
builds=0
check() {
    local name="$1"; shift
    (
        local result=0
        if bash bsh/build.sh zoxel --release --check "$@" --out "lint_${name}" > "tst/lint_build_${name}.log" 2>&1; then
            echo "+ [${name}] builds ($*)"
        else
            result=1
            echo "!! [${name}] doesn't build ($*), tst/lint_build_${name}.log:"
            grep -m 10 -E "error" "tst/lint_build_${name}.log"
        fi
        echo "${name} ${result}" >> tst/lint_build_status
    ) &
}
mkdir -p tst
rm -f tst/lint_build_status
# every script a forge's workflow runs is there (moved into bsh/devops, codeberg's builds all failed from 2026-12-20)
workflows=0
while IFS=: read -r file script; do
    [[ -e "${script}" ]] || { echo "!! [${file}] names a missing [${script}]"; workflows=1; }
done < <(grep -oE "bsh/[A-Za-z0-9_/-]+\.sh" -r .forgejo .github | sort -u)
(( workflows )) || echo "+ [workflows] name scripts that exist"
echo "workflows ${workflows}" >> tst/lint_build_status
# make run's first step: every flecs patch applies, or is seen as applied (a patch's text edited, even a comment in it,
#   no longer matches the flecs.c it was applied to)
if [[ -f inc/flecs/flecs.c ]]; then
    if bash bsh/devops/flecs_fix.sh > tst/lint_build_flecs.log 2>&1; then
        echo "+ [flecs] patches applied"
        echo "flecs 0" >> tst/lint_build_status
    else
        echo "!! [flecs] patches don't apply, tst/lint_build_flecs.log:"
        grep -m 5 '!!' tst/lint_build_flecs.log
        echo "flecs 1" >> tst/lint_build_status
    fi
fi
if [[ ${host_os} == "windows" ]]; then
    check windows_opengl --windows --opengl
    check windows_vulkan --windows --vulkan
else
    case "$(uname -m)" in
        x86_64) host_arch=x64 ;;
        aarch64) host_arch=arm ;;
        *) echo "!! unsupported architecture: $(uname -m)"; exit 2 ;;
    esac
    for arch in x64 arm; do
        compiler=$(get_compiler "${host_arch}" "${arch}" linux)
        if ! command -v "${compiler}" > /dev/null 2>&1; then
            echo "- [linux_${arch}] skipped, missing ${compiler}"
            continue
        fi
        check "linux_${arch}_headless" --linux "--${arch}" --headless
        check "linux_${arch}_opengl" --linux "--${arch}" --opengl
        if [[ ${arch} == "${host_arch}" ]]; then
            check "linux_${arch}_timings" --linux "--${arch}" --logs --timings
        fi
        if printf '#include <vulkan/vulkan.h>\n#include <shaderc/shaderc.h>\n' | "${compiler}" -E -x c - > /dev/null 2>&1; then
            check "linux_${arch}_vulkan" --linux "--${arch}" --vulkan
        else
            echo "- [linux_${arch}_vulkan] skipped, missing Vulkan or shaderc headers"
        fi
    done
    if command -v x86_64-w64-mingw32-gcc > /dev/null 2>&1 &&
       command -v x86_64-w64-mingw32-g++ > /dev/null 2>&1; then
        check windows_opengl --windows --x64 --opengl
        if [[ -f ext/vulkan_windows/mingw64/include/vulkan/vulkan.h ]]; then
            check windows_vulkan --windows --x64 --vulkan
        else
            echo "- [windows_vulkan] skipped, missing Windows Vulkan SDK files"
        fi
    else
        echo "- [windows] skipped, missing MinGW x64 toolchain"
    fi
fi
wait
while read -r name result; do
    builds=$((builds + 1))
    failed=$((failed + result))
done < tst/lint_build_status
if [[ ${builds} == 0 ]]; then
    echo "[tst] [lint_builds] FAILED, no supported build toolchains found"
    exit 1
fi
echo "[tst] [lint_builds] $([[ ${failed} == 0 ]] && echo PASSED || echo FAILED) [${builds}] builds, [${failed}] failed"
[[ ${failed} == 0 ]]
