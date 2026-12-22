#!/usr/bin/env bash
# Picks a system from a list to type into: its name, where it's written, where it's registered, its phase and query
#   bash bsh/find/system.sh [word] [--module <name or folder>]
#   word: in its name, files or query, i.e. RenderDistance: every system that uses it
#   in a pipe or a script it asks nothing and prints every match, a line each (bsh/find/callbacks.sh)
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/find/pick.sh
source bsh/find/callbacks.sh
pick_callback system "$@"
