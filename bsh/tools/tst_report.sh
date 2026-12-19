#!/usr/bin/env bash
# Merges bsh/tst.sh's results (one tsv per shard, tst.sh all --shard) into a report: CI's run summary, the files the
#   readme's badges read (served by the pages site, deus.codeberg.page/tests/)
#   bash bsh/tools/tst_report.sh <results dir> <out dir>
#   out: results.tsv (every test by name: name, seconds, PASSED/FAILED, why it failed), badge.json and slow.json (shields.io's
#     endpoint badges), meta.json (counts, when, which commit), summary.md (markdown for the run's page)
#   zox_tst_report_shards=<n>: the native and XR shards expected, fewer files fails the report
#   zox_tst_report_modules=<n>: isolated module suites expected (default: every module); results named <module>/<test>
#   web and android runners write results_web.tsv / results_android.tsv, reported as web/<test> and android/<test>,
#     the vulkan suite (tst.sh --vulkan-suite) results_vulkan.tsv as vulkan/<test>
#   zox_tst_report_sha, zox_tst_report_url: the commit and run, put in meta.json and the summary
# exit code 0 when every test passed and no shard is missing
set -euo pipefail

in="${1:?the results dir}"
out="${2:?the out dir}"
budget=3     # seconds a test should take at most (doc/plans/tests.md)
shards="${zox_tst_report_shards:-0}"
modules="${zox_tst_report_modules:-$(bash bsh/devops/module_deps.sh --list | wc -l)}"
sha="${zox_tst_report_sha:-}"
url="${zox_tst_report_url:-}"

mkdir -p "${out}"
shopt -s nullglob
files=("${in}"/*.tsv)
shard_files=("${in}"/results_[0-9]*.tsv "${in}"/results_xr_[0-9]*.tsv)
module_files=("${in}"/results_module_*.tsv)
{
    for file in "${files[@]}"; do
        name="${file##*/}"
        if [[ $name == results_module_*.tsv ]]; then
            module="${name#results_module_}"
            module="${module%.tsv}"
            awk -F'\t' -v OFS='\t' -v module="$module" 'NF >= 3 { $1 = module "/" $1; print }' "$file"
        elif [[ $name == results_web.tsv || $name == results_android.tsv || $name == results_vulkan.tsv ]]; then
            platform="${name#results_}"
            platform="${platform%.tsv}"
            awk -F'\t' -v OFS='\t' -v platform="$platform" 'NF >= 3 { $1 = platform "/" $1; print }' "$file"
        else
            awk -F'\t' 'NF >= 3' "$file"
        fi
    done
} | sort -t$'\t' -k1,1 > "${out}/results.tsv"

total=$(wc -l < "${out}/results.tsv" | tr -d ' ')
failed=$(awk -F'\t' '$3 != "PASSED"' "${out}/results.tsv" | wc -l | tr -d ' ')
passed=$((total - failed))
slow=$(awk -F'\t' -v b="${budget}" '$2 + 0 > b' "${out}/results.tsv" | wc -l | tr -d ' ')
minutes=$(awk -F'\t' '{ s += $2 } END { printf "%.1f", s / 60 }' "${out}/results.tsv")
missing=0
(( shards > ${#shard_files[@]} )) && missing=$((shards - ${#shard_files[@]}))
missing_modules=0
(( modules > ${#module_files[@]} )) && missing_modules=$((modules - ${#module_files[@]}))

color="brightgreen"
[[ ${failed} != 0 || ${missing} != 0 || ${missing_modules} != 0 || ${total} == 0 ]] && color="red"
message="${passed}/${total} passed"
[[ ${missing} != 0 ]] && message="${message}, ${missing} shards lost"
[[ ${missing_modules} != 0 ]] && message="${message}, ${missing_modules} module suites lost"
slow_color="brightgreen"
[[ ${slow} != 0 ]] && slow_color="yellow"

printf '{"schemaVersion":1,"label":"tests","message":"%s","color":"%s"}\n' "${message}" "${color}" > "${out}/badge.json"
printf '{"schemaVersion":1,"label":"tests over %ss","message":"%s of %s","color":"%s"}\n' \
    "${budget}" "${slow}" "${total}" "${slow_color}" > "${out}/slow.json"
printf '{"date":"%s","sha":"%s","run":"%s","total":%s,"passed":%s,"failed":%s,"slow":%s,"budget":%s,"minutes":%s,"missing_shards":%s,"missing_modules":%s}\n' \
    "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "${sha}" "${url}" "${total}" "${passed}" "${failed}" "${slow}" "${budget}" \
    "${minutes}" "${missing}" "${missing_modules}" > "${out}/meta.json"

{
    echo "## Tests"
    echo
    echo "**${passed}/${total} passed**, ${failed} failed, ${slow} over ${budget}s, ${minutes} minutes of tests in all."
    [[ -n "${sha}" ]] && echo && echo "Commit \`${sha:0:9}\`."
    if [[ ${missing} != 0 ]]; then
        echo
        echo "**${missing} of ${shards} shards wrote no results**: their runner died or was cancelled, see their logs."
    fi
    if [[ ${missing_modules} != 0 ]]; then
        echo
        echo "**${missing_modules} of ${modules} module suites wrote no results**: see their jobs' logs."
    fi
    if [[ ${failed} != 0 ]]; then
        echo
        echo "### Failed"
        echo
        echo "| Test | Seconds | Why |"
        echo "|---|---:|---|"
        awk -F'\t' '$3 != "PASSED" { why = $4; gsub(/\|/, "\\|", why); printf "| `%s` | %s | %s |\n", $1, $2, why }' \
            "${out}/results.tsv"
    fi
    echo
    echo "### Slowest"
    echo
    echo "| Test | Seconds | Result |"
    echo "|---|---:|---|"
    sort -t$'\t' -k2,2rn "${out}/results.tsv" | awk -F'\t' 'NR <= 15 { printf "| `%s` | %s | %s |\n", $1, $2, $3 }'
} > "${out}/summary.md"

cat "${out}/summary.md"
[[ ${color} == "brightgreen" ]]
