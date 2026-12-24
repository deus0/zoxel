#!/usr/bin/env bash
# The maps tool on dumps made by hand (bsh/lint/maps.c), no game
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
work=$(mktemp -d)
"${CC:-$(host_cc)}" -std=gnu99 -O2 -Wall -Werror bsh/lint/maps.c -lm -o "$work/maps"
mkdir "$work/before" "$work/after"
"$work/maps" "$work/before" "$work/after"
