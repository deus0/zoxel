#!/usr/bin/env bash
# A Quest on adb, for scripted tests (its tracking prompt dismissed if it lost tracking, as after a reboot)
#   bash bsh/vr/quest.sh wake          kept awake (its proximity sensor held), the "Finding position in room" prompt
#                                      dismissed (Continue without tracking: a key event), muted
#   bash bsh/vr/quest.sh play f.txt  each line of f.txt a control command or 'wait N', a screenshot after each; the app
#                                      launched silent (debug.zoxel.mute: --mute)
#                                      (tst/vr/play_N.png); always ends asleep, even if stopped
#   bash bsh/vr/quest.sh sleep         back to normal: the sensor its own again, the app stopped, the test props cleared
#   bash bsh/vr/quest.sh multiview     at three scripted head turns (the control pipe's head), the world held still
#                                      (time off), shot drawn each eye alone then both in one pass (views eyes|both):
#                                      the two match (RMSE near 0, screenshots in tst/vr/) if multiview's right
# Needs the xr test build installed (bash bsh/android/build.sh zoxel --debug --tests --vulkan --xr --install).
# Watch the battery (doc/howto/playtest.md): it prints its level each time.
set -uo pipefail
pkg=org.zoxel.xr.debug
out=tst/vr

battery() { adb shell dumpsys battery | grep -E 'level|AC powered' | tr -d ' ' | tr '\n' ' '; echo; }

wake() {
    battery
    for _ in $(seq 15); do adb shell input keyevent KEYCODE_VOLUME_DOWN; done
    adb shell am broadcast -a com.oculus.vrpowermanager.prox_close > /dev/null
    sleep 3
    # the tracking prompt's focused button is "Continue without tracking"
    adb shell input keyevent KEYCODE_BUTTON_A
    sleep 1
    adb shell input keyevent KEYCODE_ENTER
}

sleep_quest() {
    adb shell am force-stop $pkg
    adb shell "setprop debug.zoxel.multiview ''; setprop debug.zoxel.control ''; setprop debug.zoxel.mute ''"
    adb shell am broadcast -a com.oculus.vrpowermanager.automation_disable > /dev/null
    battery
}

# a line into the app's control pipe (debug/ins/control.c), given up if the app isn't reading it
control() { printf '%s\n' "$1" | timeout 10 adb shell -T "run-as $pkg sh -c 'cat > files/control'"; }

# one launch, multiview on: the world held still at each head turn, shot drawn each eye alone then both in one pass
capture() {
    adb shell setprop debug.zoxel.control /data/user/0/$pkg/files/control
    adb shell setprop debug.zoxel.multiview 1
    adb shell setprop debug.zoxel.mute 1     # the app silent (--mute), not only the headset's volume
    adb shell am force-stop $pkg
    adb shell monkey -p $pkg -c android.intent.category.LAUNCHER 1 > /dev/null
    sleep 70
    for turn in "0 0" "25 0" "0 -20"; do
        control "time on"
        control "head $turn"
        sleep 4
        control "time off"
        sleep 1
        control "views eyes"
        sleep 2
        adb exec-out screencap -p > "$out/eyes_${turn// /_}.png"
        control "views both"
        sleep 2
        adb exec-out screencap -p > "$out/both_${turn// /_}.png"
    done
    adb shell am force-stop $pkg
}

rmse() { magick compare -metric RMSE "$1" "$2" null: 2>&1 | sed 's/.*(\(.*\))/\1/'; }

multiview() {
    mkdir -p $out
    rm -f $out/eyes_*.png $out/both_*.png
    capture
    for f in $out/eyes_*.png $out/both_*.png; do magick "$f" -resize 25% "$f"; done
    for turn in 0_0 25_0 0_-20; do
        echo "head $turn: each eye alone against both in one pass [$(rmse $out/eyes_$turn.png $out/both_$turn.png)]"
    done
    echo "each eye alone, head 0 against 25: [$(rmse $out/eyes_0_0.png $out/eyes_25_0.png)] (a turn, for scale)"
}

# a scripted play: each line of a file a control command (or "wait N"), a screenshot after each (tst/vr/play_N.png)
play() {
    local file=$1 n=0
    mkdir -p "$out" || return
    adb shell setprop debug.zoxel.control /data/user/0/$pkg/files/control || return
    adb shell setprop debug.zoxel.mute 1 || return     # the app silent (--mute), not only the headset's volume
    adb shell am force-stop $pkg || return
    adb shell monkey -p $pkg -c android.intent.category.LAUNCHER 1 > /dev/null || return
    sleep 70
    while IFS= read -r -u 3 line || [[ -n $line ]]; do
        [[ -z $line || $line == \#* ]] && continue
        if [[ $line == wait\ * ]]; then sleep "${line#wait }" || return; continue; fi
        control "$line" || return
        sleep 3
        n=$((n + 1))
        adb exec-out screencap -p > "$out/play_$n.png" || return
        echo "play_$n: $line"
    done 3< "$file"
}

case ${1:-} in
    wake) wake ;;
    sleep) sleep_quest ;;
    multiview) trap sleep_quest EXIT; wake; multiview ;;
    play)
        if [[ $# != 2 || ! -f $2 || ! -r $2 ]]; then
            echo "usage: $0 play <readable commands file>" >&2
            exit 2
        fi
        trap sleep_quest EXIT
        wake && play "$2"
        ;;
    *) echo "usage: $0 wake|sleep|multiview|play <commands file>" >&2; exit 2 ;;
esac
