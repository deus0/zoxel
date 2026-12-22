#!/usr/bin/env bash
# Picks an observer from a list to type into: its name, where it's written, where it's registered, its event and query
#   bash bsh/find/observer.sh [word] [--module <name or folder>]
#   word: in its name, files or query, i.e. Generating: everything that reacts to it
#   in a pipe or a script it asks nothing and prints every match, a line each (bsh/find/callbacks.sh)
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/find/pick.sh
source bsh/find/callbacks.sh
pick_callback observer "$@"
