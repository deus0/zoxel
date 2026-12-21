#!/usr/bin/env bash
# A Quest on adb, for scripted tests (its tracking prompt dismissed if it lost tracking, as after a reboot)
#   bash bsh/vr/quest.sh wake          kept awake (its proximity sensor held), the "Finding position in room" prompt
#                                      dismissed (Continue without tracking: a key event), muted
#   bash bsh/vr/quest.sh play f.txt  each line of f.txt a control command or 'wait N', a screenshot after each; the app
#                                      launched silent (debug.zoxel.mute: --mute), in its newest save or a new game
#                                      (debug.zoxel.autostart continue: --continue)
#                                      (tst/vr/play_N.png); always ends asleep, even if stopped; its log tst/vr/play.log
#                                      - profile <name> ... profile end profile part of it (no shot after them): its
#                                        raw data copied to tst/vr/profile/<name>/, summed up (tst/vr/perf.txt)
#   bash bsh/vr/quest.sh orient        which way up the view's drawn: red and blue cubes (control's cubes) shot with post
#                                      processing on then off, red above blue in each eye or it fails (a flip, a new headset)
#   bash bsh/vr/quest.sh sleep         back to normal: the sensor its own again, the app stopped, the test props cleared
#   bash bsh/vr/quest.sh multiview [post]  at three scripted head turns (the control pipe's head), the world held
#                                      still (time off), shot drawn each eye alone then both in one pass (views
#                                      eyes|both): the two match (RMSE near 0, screenshots in tst/vr/) if multiview's
#                                      right; post 0|1 sets Post Processing first (1: through the eyes' targets); the
#                                      app's log (tst/vr/multiview.log) must say multiview passes [1.00] while both
#                                      draw, or the multiview pass didn't run (gl: --opengl build, vulkan: --vulkan)
# Needs the xr test build installed (bash bsh/android/build.sh zoxel --debug --tests --vulkan --xr --install).
# Perf: a release test build (--release --signed --tests), zox_quest_pkg=org.zoxel.xr; the debug build is -O0.
# Watch the battery (doc/howto/playtest.md): it prints its level each time.
set -uo pipefail
pkg=${zox_quest_pkg:-org.zoxel.xr.debug}    # a release test build (--release --tests, -O3, for perf): org.zoxel.xr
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
    adb shell "setprop debug.zoxel.multiview ''; setprop debug.zoxel.control ''; setprop debug.zoxel.mute ''; setprop debug.zoxel.autostart ''"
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
    adb logcat -c
    adb shell monkey -p $pkg -c android.intent.category.LAUNCHER 1 > /dev/null
    sleep 3
    timeout 150 adb logcat --pid="$(adb shell pidof $pkg)" > "$out/multiview.log" 2>&1 &
    sleep 67
    [[ -n $1 ]] && control "setting Post Processing $1" && sleep 3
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
    # the shots are the system's view, not the app's, if it stopped (each eye alone crashed vulkan's multiview)
    if ! adb shell pidof $pkg > /dev/null; then
        echo "!! the app stopped during the shots: they're not its view"
    fi
    adb shell am force-stop $pkg
    wait
}

rmse() { magick compare -metric RMSE "$1" "$2" null: 2>&1 | sed 's/.*(\(.*\))/\1/'; }

multiview() {
    mkdir -p $out
    rm -f $out/eyes_*.png $out/both_*.png
    capture "${1:-}"
    for f in $out/eyes_*.png $out/both_*.png; do magick "$f" -resize 25% "$f"; done
    # the fps log's multiview passes a frame (openxr/runtime.c): 1 while both eyes are drawn in one pass
    echo "multiview passes a frame, as logged: $(grep -o 'multiview passes \[[0-9.]*\]' $out/multiview.log | sort | uniq -c | tr '\n' ' ')"
    for turn in 0_0 25_0 0_-20; do
        echo "head $turn: each eye alone against both in one pass [$(rmse $out/eyes_$turn.png $out/both_$turn.png)]"
    done
    echo "each eye alone, head 0 against 25: [$(rmse $out/eyes_0_0.png $out/eyes_25_0.png)] (a turn, for scale)"
    echo "both in one pass, head 0 against 25: [$(rmse $out/both_0_0.png $out/both_25_0.png)] (near 0: the view didn't turn)"
}

# a scripted play: each line of a file a control command (or "wait N"), a screenshot after each (tst/vr/play_N.png)
play() {
    local file=$1 n=0 profiling=0
    mkdir -p "$out" || return
    adb shell setprop debug.zoxel.control /data/user/0/$pkg/files/control || return
    adb shell setprop debug.zoxel.mute 1 || return     # the app silent (--mute), not only the headset's volume
    adb shell setprop debug.zoxel.autostart continue || return    # no menus: the newest save, else a new game
    adb shell am force-stop $pkg || return
    adb logcat -c
    adb shell monkey -p $pkg -c android.intent.category.LAUNCHER 1 > /dev/null || return
    sleep 3
    adb logcat --pid="$(adb shell pidof $pkg)" > "$out/play.log" 2>&1 &
    local logcat=$!
    sleep 67
    while IFS= read -r -u 3 line || [[ -n $line ]]; do
        [[ -z $line || $line == \#* ]] && continue
        if [[ $line == wait\ * ]]; then sleep "${line#wait }" || break; continue; fi
        control "$line" || break
        sleep 3
        # no shots while profiling: a screencap's own cost isn't the game's
        [[ $line == profile\ end ]] && profiling=0 && continue
        [[ $line == profile* ]] && profiling=1 && continue
        [[ $profiling == 1 ]] && continue
        n=$((n + 1))
        adb exec-out screencap -p > "$out/play_$n.png" || break
        echo "play_$n: $line"
    done 3< "$file"
    kill $logcat 2> /dev/null
    profile_summary
}

# the profiles a play made (profile <name> ... profile end: the app's files/tst/profile/<name>/, its raw data),
#  copied into tst/vr/profile/ and summed up (bsh/tools/profile_summary.sh: each one's summary.txt)
profile_summary() {
    local names
    names=$(adb shell "run-as $pkg ls files/tst/profile" 2> /dev/null) || return 0
    for name in $names; do
        mkdir -p "$out/profile/$name"
        for file in frames.csv systems.csv names.csv observers.csv; do
            adb exec-out "run-as $pkg cat files/tst/profile/$name/$file" > "$out/profile/$name/$file"
        done
        bash bsh/tools/profile_summary.sh "$out/profile/$name"
    done
}

# the middle (mean row) of a colour's pixels in an eye (left 0, right 1) of a shot, -1 if none: a stray pixel
#  elsewhere moves it little, where a box's top it would
colour_row() {
    local shot=$1 eye=$2 colour=$3 w
    w=$(magick "$shot" -format %w info:) || return
    magick "$shot" -crop $((w / 2))x+$((eye * w / 2))+0 +repage -fuzz 35% -fill black +opaque "$colour" \
        -fill white -opaque "$colour" -alpha off -colorspace gray -scale '1x!' -depth 16 txt:- |
        awk -F'[,:() ]+' 'NR > 1 { v = $3; s += v; m += v * $2 } END { print (s > 0 ? int(m / s) : -1) }'
}

# red above blue (their pixels' middles) in both eyes of each shot (play_1 post on, play_2 post off): 0 if all upright
orient() {
    local file=$out/orient.txt failed=0 shot eye red blue
    mkdir -p "$out" || return
    printf 'wait 20\nsetting Post Processing 1\ncubes\nsetting Post Processing 0\nsetting Post Processing 1\n' > "$file"
    rm -f "$out"/play_*.png
    play "$file" || return
    for shot in 2 3; do
        for eye in 0 1; do
            red=$(colour_row "$out/play_$shot.png" $eye '#ff0000')
            blue=$(colour_row "$out/play_$shot.png" $eye '#0000ff')
            if (( red < 0 || blue < 0 || red >= blue )); then
                echo "!! play_$shot eye $eye: red at [$red], blue at [$blue], not red above blue"
                failed=1
            else
                echo "play_$shot eye $eye: upright (red [$red], blue [$blue])"
            fi
        done
    done
    return $failed
}

case ${1:-} in
    wake) wake ;;
    sleep) sleep_quest ;;
    multiview) trap sleep_quest EXIT; wake; multiview "${2:-}" ;;
    orient) trap sleep_quest EXIT; wake && orient ;;
    play)
        if [[ $# != 2 || ! -f $2 || ! -r $2 ]]; then
            echo "usage: $0 play <readable commands file>" >&2
            exit 2
        fi
        trap sleep_quest EXIT
        wake && play "$2"
        ;;
    *) echo "usage: $0 wake|sleep|multiview|orient|play <commands file>" >&2; exit 2 ;;
esac
