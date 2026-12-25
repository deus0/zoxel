#!/usr/bin/env bash
# One test's time in doc/stats/tests.md, its row's the last time it was measured: when, and on what
#   bash bsh/tests/times.sh <test>                      prints its row's: seconds, date, system (nothing if it has none)
#   bash bsh/tests/times.sh <test> <seconds> [doc]      sets it, a passed run's (bsh/tst.sh does by itself, CI doesn't)
#   - left as it is while it's within a quarter (or a second) of it and under a week old: not a change to commit every run
#   - runs side by side take turns (a folder as the lock: git bash has no flock), the rows stay longest first
set -euo pipefail
name="$1"
seconds="${2:-}"
doc="${3:-$(dirname "$0")/../../doc/stats/tests.md}"
[[ -f ${doc} ]] || exit 0
row() {
    tr -d '\r' < "${doc}" | awk -F' *[|] *' -v name="\`${name}\`" '/^### Per-test/ { on = 1 } on && $2 == name { print $3, $5, $6; exit }'
}
if [[ -z ${seconds} ]]; then
    row
    exit 0
fi
lock="${doc}.lock"
for ((i = 0; ; i++)); do
    mkdir "${lock}" 2> /dev/null && break
    # a killed run's: none holds it for a minute
    [[ -n $(find "${lock}" -maxdepth 0 -mmin +1 2> /dev/null) ]] && rmdir "${lock}" 2> /dev/null && continue
    (( i > 100 )) && { echo "!! ${doc} is locked, ${name}'s time isn't kept" >&2; exit 0; }
    sleep 0.1
done
new="${doc}.$$"
trap 'rm -f "${new}"; rmdir "${lock}" 2> /dev/null || true' EXIT
read -r had date _ <<< "$(row)" || true
if [[ -n ${date:-} ]] && awk -v a="${had}" -v b="${seconds}" 'BEGIN { d = a > b ? a - b : b - a; exit !(d <= 1 || d <= a / 4) }' &&
    [[ ! ${date} < $(date -d "7 days ago" +%F 2> /dev/null || date -v-7d +%F) ]]; then
    exit 0
fi
system=linux
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) system=windows ;; Darwin) system=mac ;; esac
ending=""
[[ -n $(head -n 1 "${doc}" | tr -cd '\r' | od -An -c) ]] && ending=$'\r'     # grep passes over it on windows
{
    tr -d '\r' < "${doc}" | awk '{ print } /^### Per-test/ { on = 1 } on && /^\| ---/ { exit }'
    {
        tr -d '\r' < "${doc}" | awk -F' *[|] *' -v name="\`${name}\`" '/^### Per-test/ { on = 1 } on && /^\| `/ && $2 != name'
        printf '| `%s` | %.2f | Pass | %s | %s |\n' "${name}" "${seconds}" "$(date +%F)" "${system}"
    } | LC_ALL=C sort -s -t'|' -k3,3rn
} | awk -v ending="${ending}" '{ printf "%s%s\n", $0, ending }' > "${new}"
mv "${new}" "${doc}"
