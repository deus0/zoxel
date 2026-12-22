# pick_line <prompt> <preview command, {} its line>: one of stdin's lines (name, tab, the rest) to stdout, sourced by
#   bsh/find/ (module, system, observer)
#   in a terminal: a list to type into and pick from (fzf, or bash's numbered list without it)
#   not in one (a script, a pipe): every line as it is, no question; zox_pick=1 asks anyway, i.e. line="$(zox_pick=1 bash ..)"
pick_line() {
    if [[ (! -t 1 && "${zox_pick:-0}" != 1) || ! -t 2 ]]; then
        cat
    elif command -v fzf > /dev/null; then
        fzf --delimiter=$'\t' --prompt="$1> " --preview="$2" --preview-window=down,60% --select-1 --exit-0
    else
        local lines line
        mapfile -t lines
        PS3="$1 (a number): "
        select line in "${lines[@]}"; do [[ -n "${line}" ]] && { echo "${line}"; break; }; done < /dev/tty
    fi
}
