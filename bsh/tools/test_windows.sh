#!/usr/bin/env bash
# Every test's window, whether it reads the screen, and the size its screenshots take
#   bash bsh/tool.sh test_windows
# for every test registered in src/*/tst and gam/*/tst (tst_add): its name, file:line, the window it runs
# at (zox_tst_set_args "--window WxH", else the app's default, src/apps's default_window_size), whether its
# file reads the screen (zox_gpu_read_screen, glReadPixels, zox_tst_pixel, screenshot), and the KB its
# screenshot folders in tst/ take. Sorted by screenshot size, biggest first. bash and grep only.
set -euo pipefail
cd "$(dirname "$0")/../.."
shopt -s nullglob

# the app's default window size: default_window_size = { 1280, 720 } in src/apps
default_window="?"
for f in src/apps/set/*.c; do
    line=$(grep -h 'default_window_size = {' "$f" | head -1) || true
    [[ -n ${line:-} ]] || continue
    nums=${line#*\{}          # " 1280, 720 };"
    nums=${nums%%\}*}         # " 1280, 720 "
    w=${nums%%,*}; h=${nums##*,}
    w=${w// /}; h=${h// /}
    if [[ $w == [0-9]* && $h == [0-9]* ]]; then
        default_window="${w}x${h}"
        break
    fi
done

{
for dir in src/*/tst gam/*/tst src/*/*/tst gam/*/*/tst; do
    [[ -d $dir ]] || continue
    for file in "$dir"/*.c; do
        [[ -f $file ]] || continue
        grep -q 'zox_tst_add(' "$file" || continue
        # whether the file reads the screen: the gpu's readback, glReadPixels, a pixel helper, a screenshot
        screen_reads="no"
        if grep -Eq 'zox_gpu_read_screen|glReadPixels|zox_tst_pixel|screenshot' "$file"; then
            screen_reads="yes"
        fi
        while IFS= read -r hit; do
            [[ $hit == *'zox_tst_add("'* ]] || continue   # a real registration, not a comment mentioning it
            ln=${hit%%:*}                     # its line in the file
            rest=${hit#*:}
            rest=${rest#*\"}                   # the test's name: the first quoted word of zox_tst_add
            name=${rest%%\"*}
            [[ -n $name ]] || continue
            # the window this test sets with zox_tst_set_args, else the app's default
            window=""
            argsline=$(grep -h "zox_tst_set_args(\"$name\"," "$file" | head -1) || true
            if [[ -n ${argsline:-} ]]; then
                window=$(printf '%s' "$argsline" | grep -o '[0-9]\+x[0-9]\+' | head -1) || true
            fi
            [[ -n ${window:-} ]] || window="$default_window (default)"
            # the KB its screenshots take in tst/: every folder named for it (outputs live in tst/<folder>/<test>/)
            size=0
            for d in tst/*/"$name" tst/*/*/"$name"; do
                [[ -d $d ]] || continue
                kb=$(du -sk "$d")
                size=$((size + ${kb%%[!0-9]*}))
            done
            printf '%s\t%s:%s\t%s\t%s\t%s\n' "$name" "$file" "$ln" "$window" "$screen_reads" "$size"
        done < <(grep -n 'zox_tst_add(' "$file")
    done
done
} | sort -t$'\t' -k5,5nr -k1,1
