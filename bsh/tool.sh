#!/usr/bin/env bash
# Runs a tool of bsh/tools/: captures and dumps to look at, not checks (those are bsh/tst.sh)
#   bash bsh/tool.sh <name> [args]   (bsh/tools/<name>.sh)
#   bash bsh/tool.sh list            (each tool and its first line)
set -euo pipefail
cd "$(dirname "$0")/.."
name="${1:-list}"
shift || true
if [[ "${name}" == "list" ]]; then
    for tool in bsh/tools/*.sh; do
        printf '%-24s %s\n' "$(basename "${tool}" .sh)" "$(sed -n '2s/^# *//p' "${tool}")"
    done
    exit 0
fi
if [[ ! "${name}" =~ ^[a-z_0-9]+$ || ! -f "bsh/tools/${name}.sh" ]]; then
    echo "!! no tool [${name}], see: bash bsh/tool.sh list" >&2
    exit 2
fi
export zox_tst_tool=1    # its tests draw at full size (bsh/tst.sh)
exec bash "bsh/tools/${name}.sh" "$@"
