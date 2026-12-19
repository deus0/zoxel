#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
${CC:-cc} -std=c99 -Wall -Wextra -Werror -pedantic bsh/tests/base.c -o "$build_dir/base"
"$build_dir/base"
