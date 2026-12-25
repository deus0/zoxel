#!/usr/bin/env bash
# The sounds of tests as wavs to listen to: songs, battle songs, voices, instruments, jingles (src/sounds/tst/listen.c)
#   bash bsh/tool.sh listen <test>...    one or more of the tests below
#   bash bsh/tool.sh listen              names them
#   - out/listen/<test>/, the ones of its last time gone first; run without it the tests write none
set -uo pipefail
cd "$(dirname "$0")/../.."
tests=(music_compose music_theme music_styles music_battle sound_balance sound_instruments sound_graph_synths hit_sounds smash_takes jingles
    voice_sounds)
if [[ $# == 0 ]]; then
    printf '%s\n' "${tests[@]}"
    exit 0
fi
for name in "$@"; do
    [[ " ${tests[*]} " == *" ${name} "* ]] || { echo "!! [${name}] has no sounds, one of: ${tests[*]}" >&2; exit 2; }
done
code=0
for name in "$@"; do
    folder="${PWD}/out/listen/${name}"
    mkdir -p "${folder}"
    find -P "${folder}" -maxdepth 1 -type f -name '*.wav' -delete
    zox_tst_listen="${folder}" bash bsh/tst.sh "${name}" < /dev/null || code=1
    ls "${folder}"/*.wav
done
exit "${code}"
