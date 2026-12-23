#!/usr/bin/env bash
# pictures of a web page in a headless browser: a game's web build (bsh/devops/web.sh), or any page, i.e. the site's
#   bash bsh/tool.sh web_view zixel                                  bin/zixel_web, after 10 seconds
#   bash bsh/tool.sh web_view zixel --args "--autostart" --wait 30   the game's launch arguments
#   bash bsh/tool.sh web_view zixel --wait 8 --key Enter --wait 5 --hold KeyD 2
#   bash bsh/tool.sh web_view ~/projects/pages/index.html#zixel --js "document.getElementById('play').click()"
#   zox_web_view_size=390x844 bash bsh/tool.sh web_view ~/projects/pages/about.html      a phone's
# - what follows it is done in order: --wait <seconds>, --key <code>, --hold <code> <seconds>, --js <code> (its
#   value printed), --shot <name>; a last picture is always taken (with no --wait first, after 10 seconds, 1 for a page)
# - pictures and the page's console in out/web_view/ (zox_web_view_out); exit 1 if the page had an error
# - chromium is web_tst.sh's (web/playwright), else the system's. It's driven through its devtools pipe: a message a
#   json ending in a 0 byte, sent on its fd 3 and read from its fd 4. webgl is software (swiftshader), slow
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
page="${1:-}"
shift || true
[[ -n "${page}" ]] || { sed -n '2,13s/^# \{0,1\}//p' "${BASH_SOURCE[0]}"; exit 2; }
out="${zox_web_view_out:-${root}/out/web_view}"
size="${zox_web_view_size:-1280x720}"

# the page's address: a game, a file (with its #part), or an address as it is
arguments=""
[[ "${1:-}" == "--args" ]] && { arguments="?args=${2// /%20}"; shift 2; }
settle=1
if [[ "${page}" == *://* ]]; then
    name="${page##*/}" address="${page}"
elif [[ -f "${page%%#*}" ]]; then
    name="$(basename "${page%%#*}" .html)" address="file://$(realpath "${page%%#*}")"
    [[ "${page}" == *"#"* ]] && { name="${page##*#}"; address+="#${page##*#}"; }
else
    name="${page}" address="file://${root}/bin/${page}_web/index.html${arguments}"
    [[ -f "${root}/bin/${page}_web/index.html" ]] || { echo "!! no web build of [${page}], run bash bsh/devops/web.sh ${page} --release"; exit 2; }
    settle=10
fi

shopt -s nullglob
browsers=("${root}"/web/playwright/chromium-*/chrome-linux*/chrome)
browser="${browsers[*]: -1}"; browser="${browser:-$(command -v chromium || command -v google-chrome || true)}"
[[ -n "${browser}" ]] || { echo "!! no chromium, bash bsh/tests/web_tst.sh gets one"; exit 2; }

mkdir -p "${out}"
work="$(mktemp -d)"
mkfifo "${work}/to" "${work}/from"
log="${out}/${name}.log"
: > "${log}"
"${browser}" --headless --no-sandbox --hide-scrollbars --remote-debugging-pipe --user-data-dir="${work}/profile" \
    --use-angle=swiftshader --enable-unsafe-swiftshader --ignore-gpu-blocklist --allow-file-access-from-files \
    --autoplay-policy=no-user-gesture-required --window-size="${size/x/,}" about:blank \
    3< "${work}/to" 4> "${work}/from" 2> "${work}/browser.log" &
browser_pid=$!
exec 5> "${work}/to" 6< "${work}/from"
finish() {
    printf '{"id":0,"method":"Browser.close"}\0' >&5 2> /dev/null || kill "${browser_pid}" 2> /dev/null || true
    wait "${browser_pid}" 2> /dev/null || true
    rm -r "${work}" 2> /dev/null || true
}
trap finish EXIT

errors=0 loaded=0 last=0 session="" reply=""

# a message that isn't a reply: the page's console and errors, to its log
heard() {
    case "$1" in
        *'"method":"Page.loadEventFired"'*) loaded=1 ;;
        *'"method":"Runtime.consoleAPICalled"'*) sed 's/.*"args":\[{"type":"[a-z]*","value":"\{0,1\}//; s/"\{0,1\}}.*//' <<< "$1" >> "${log}" ;;
        *'"method":"Runtime.exceptionThrown"'*)
            errors=$((errors + 1))
            echo "!! page error: $(sed 's/.*"description":"\([^"]*\)".*/\1/' <<< "$1" | cut -c1-300)" | tee -a "${log}" ;;
    esac
}

# sends a command and waits for its reply: ask <method> [params as json]
ask() {
    last=$((last + 1))
    printf '{"id":%i,"method":"%s","params":%s%s}\0' "${last}" "$1" "${2:-{\}}" "${session:+,\"sessionId\":\"${session}\"}" >&5
    while IFS= read -r -d '' -t 60 -u 6 reply; do
        [[ "${reply}" == "{\"id\":${last},"* ]] && return 0
        heard "${reply}"
    done
    echo "!! no reply to [$1]"
    exit 1
}

wait_seconds() {
    local until=$((${EPOCHREALTIME/./} + $(printf '%.0f' "${1}e6"))) left message
    while left=$((until - ${EPOCHREALTIME/./})); ((left > 0)); do
        IFS= read -r -d '' -t "$(printf '%i.%06i' $((left / 1000000)) $((left % 1000000)))" -u 6 message && heard "${message}"
    done
    return 0
}

value() { sed "s/.*\"$1\":\"\{0,1\}\([^\",}]*\).*/\1/" <<< "${reply}"; }

key() {
    local text=""
    [[ "$2" == Enter ]] && text=',"text":"\r","windowsVirtualKeyCode":13'
    ask Input.dispatchKeyEvent "{\"type\":\"$1\",\"code\":\"$2\",\"key\":\"${2#Key}\"${text}}"
}

shot() {
    ask Page.captureScreenshot '{"format":"png"}'
    value data | base64 -d > "${out}/$1.png"
    echo "+ ${out}/$1.png"
}

ask Target.createTarget "{\"url\":\"about:blank\"}"
ask Target.attachToTarget "{\"targetId\":\"$(value targetId)\",\"flatten\":true}"
session="$(value sessionId)"
ask Runtime.enable
ask Page.enable
ask Emulation.setDeviceMetricsOverride "{\"width\":${size%x*},\"height\":${size#*x},\"deviceScaleFactor\":1,\"mobile\":false}"
ask Page.navigate "{\"url\":\"${address}\"}"
for ((i = 0; i < 300 && !loaded; i++)); do wait_seconds 0.1; done
(( loaded )) || echo "!! still loading after 30 seconds"
[[ "${1:-}" == "--wait" ]] || wait_seconds "${settle}"

while (( $# )); do
    case "$1" in
        --wait) wait_seconds "$2"; shift 2 ;;
        --key) key keyDown "$2"; wait_seconds 0.2; key keyUp "$2"; shift 2 ;;
        --hold) key keyDown "$2"; wait_seconds "$3"; key keyUp "$2"; shift 3 ;;
        --js)
            code="${2//\\/\\\\}"
            ask Runtime.evaluate "{\"returnByValue\":true,\"expression\":\"${code//\"/\\\"}\"}"
            [[ "${reply}" == *'"exceptionDetails"'* ]] && { errors=$((errors + 1)); echo "!! ${reply:0:400}"; }
            [[ "${reply}" == *'"value"'* ]] && value value
            shift 2 ;;
        --shot) shot "$2"; shift 2 ;;
        *) echo "!! what is [$1]"; exit 2 ;;
    esac
done
shot "${name}"
grep -q "Aborted(" "${log}" && { grep -m1 "Aborted(" "${log}"; errors=$((errors + 1)); }
echo "- [${name}] page errors [${errors}], console [$(wc -l < "${log}")] lines, ${log}"
(( errors == 0 ))
