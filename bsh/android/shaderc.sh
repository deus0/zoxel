#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
ndk="${zox_android_ndk:-${root}/and/ndk}"
abi="${zox_android_abi:-arm64-v8a}"
ndk_version="${zox_android_ndk_version:-$(basename "$(readlink -f "${ndk}")")}"
cache="${root}/and/cache/shaderc/${ndk_version}/${abi}"
library="${cache}/libshaderc.a"

if [[ -f "${library}" ]]; then
    echo "+ Using cached shaderc [${library}]"
    exit 0
fi

mkdir -p "${cache}/jni"
cat > "${cache}/jni/Android.mk" <<'EOF'
LOCAL_PATH := $(call my-dir)
$(call import-module,third_party/shaderc)
EOF
cat > "${cache}/jni/Application.mk" <<EOF
APP_ABI := ${abi}
APP_PLATFORM := android-24
APP_STL := c++_shared
APP_OPTIM := release
EOF

jobs="${zox_cores:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
echo "> Building shaderc [${ndk_version}] [${abi}]"
"${ndk}/ndk-build" \
    NDK_PROJECT_PATH="${cache}" \
    APP_BUILD_SCRIPT="${cache}/jni/Android.mk" \
    APPLICATION_MK="${cache}/jni/Application.mk" \
    NDK_OUT="${cache}/obj" \
    NDK_LIBS_OUT="${cache}" \
    -j "${jobs}" \
    libshaderc_combined

built="${cache}/c++_shared/${abi}/libshaderc.a"
if [[ -f "${built}" ]]; then
    cp "${built}" "${library}"
fi
if [[ ! -f "${library}" ]]; then
    echo "ERROR: shaderc did not produce [${library}]"
    exit 1
fi
