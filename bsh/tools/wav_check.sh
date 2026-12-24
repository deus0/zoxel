#!/usr/bin/env bash
# Wav files checked by their samples: clipping, holes, clicks, cut ends, silence (bsh/tools/wav_check.c)
#   bash bsh/tool.sh wav_check [--png] tst/sounds/*/*.wav   files, 1 if any is broken; --png draws each beside it
#   bash bsh/tool.sh wav_check --game <bin> [seconds]     what the game plays to the speakers, recorded without any (sdl's
#     disk driver, a new game, 40 seconds), then checked: tst/sounds/game.raw.wav to listen to
set -euo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
tool=bin/wav_check
if [[ ! -x ${tool} || bsh/tools/wav_check.c -nt ${tool} ]]; then
    mkdir -p bin
    "$(host_cc)" -std=gnu99 -O2 -Wall bsh/tools/wav_check.c -o "${tool}" -lm
fi
if [[ "${1:-}" != "--game" ]]; then
    [[ $# -gt 0 ]] || { echo "usage: bash bsh/tool.sh wav_check <wav files> | --game <bin> [seconds]" >&2; exit 2; }
    exec "${tool}" "$@"
fi
bin="$(realpath "${2:?usage: --game <bin> [seconds]}")"
out="$(pwd)/tst/sounds"
mkdir -p "${out}"
home="$(mktemp -d)"      # a new player, no saves
( cd "$(dirname "${bin}")" && env HOME="${home}" XDG_DATA_HOME="${home}" SDL_VIDEODRIVER=offscreen \
    SDL_AUDIO_DRIVER=disk SDL_AUDIO_DISK_OUTPUT_FILE="${out}/game.raw" zox_tst_seed=666 \
    timeout -s INT -k 10 "${3:-40}" "./$(basename "${bin}")" --autostart > "${out}/game.log" 2>&1 ) || true
grep -a "audio" "${out}/game.log" || true
"${tool}" --raw 44100 2 "${out}/game.raw"
