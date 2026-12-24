#!/usr/bin/env bash
# A profile's raw data summed up (doc/design/tools.md: the engine exports, tools summarise): fps, median, 1% low, the
#  gpu's time, the systems by average, the slowest frames whole (a timeline: each system's start and length)
#   bash bsh/tools/profile_summary.sh tst/profile/<name> [slowest frames shown, 10]
#   the folder: control's profile <name> ... profile end (a play script: bsh/vr/quest.sh play tst/vr/perf.txt pulls
#     the Quest's), its frames.csv, systems.csv, names.csv (src/_/profile/fun/export.c)
#   writes its summary.txt there too; bsh/tools/profile.c, built into bin/ when it changes
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
folder=${1:?usage: $0 <profile folder> [slowest frames shown]}
tool=bin/profile_summary
if [[ ! -x $tool || bsh/tools/profile.c -nt $tool ]]; then
    mkdir -p bin
    "$(host_cc)" -std=gnu99 -O2 -Wall bsh/tools/profile.c -o "$tool"
fi
"$tool" "$folder" "${2:-10}" | tee "$folder/summary.txt"
