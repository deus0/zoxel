#!/usr/bin/env bash
# A game's newest builds as its nightly release on github (.github/workflows/build.yml), <game>-nightly
#  - one release a game, its files swapped: uploads first, then the old ones go, never deleted, a failed upload leaves
#    the last builds there (versioned releases come later)
#  - tag: nightly is zoxel's, the others' <game>-nightly
#  - bash bsh/devops/nightly.sh <game> <folder of its packages> [how many it must have, fewer keeps the last ones]
#  - needs gh, GH_TOKEN, GH_REPO and GITHUB_SHA (a job has them)
set -euo pipefail
game="$1" folder="$2" least="${3:-1}"
tag="${game}-nightly"
[[ ${game} == zoxel ]] && tag="nightly"
shopt -s nullglob
packages=("${folder}"/*)
if (( ${#packages[@]} < least )); then
    echo "[${#packages[@]}] of [${least}] packages of ${game} built, its nightly keeps its last ones"
    exit 0
fi
gh release view "${tag}" > /dev/null 2>&1 ||
    gh release create "${tag}" --prerelease --target "${GITHUB_SHA}" --title "${game}-nightly" --notes "first build"
gh release upload "${tag}" "${packages[@]}" --clobber
new=" ${packages[*]##*/} "
gh release view "${tag}" --json assets --jq '.assets[].name' | while read -r name; do
    [[ "${new}" == *" ${name} "* ]] || gh release delete-asset "${tag}" "${name}" --yes
done
gh api -X PATCH "repos/${GH_REPO}/git/refs/tags/${tag}" -f sha="${GITHUB_SHA}" -F force=true > /dev/null
gh release edit "${tag}" --title "${game}-nightly" \
    --notes "daily build of master, $(date -u +%Y-%m-%d), at ${GITHUB_SHA}"
