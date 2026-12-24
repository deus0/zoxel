#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
"${CC:-$(host_cc)}" -std=c99 -Wall -Wextra -Werror -pedantic bsh/lint/base.c -o "$build_dir/base"
"$build_dir/base"
