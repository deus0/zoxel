#!/usr/bin/env bash
# Lint: raw ecs_ calls outside the flecs layer and state outside ECS (bsh/lint/style.c), run by bash bsh/tst.sh lint_style
#  - what's there today is allowed, a count a file (bsh/lint/style.txt), a new one fails
#  - bash bsh/lint/style.sh --save: the counts written again, after some are gone
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
work=$(mktemp -d)
"${CC:-$(host_cc)}" -std=gnu99 -O2 -Wall -Wextra -Werror bsh/lint/style.c -o "$work/style"
mapfile -t files < <(find src gam -name '*.c' | LC_ALL=C sort)
"$work/style" bsh/lint/style.txt "$@" "${files[@]}"
