files=()
for path in "${@:-doc}"; do
    if [[ -d "$path" ]]; then
        mapfile -d '' -O "${#files[@]}" -t files < <(find "$path" -name '*.md' -type f -print0 | sort -z)
    elif [[ -f "$path" && "$path" == *.md ]]; then
        files+=("$path")
    else
        printf 'Expected a Markdown file or directory: %s\n' "$path" >&2
        exit 2
    fi
done
if (( ! ${#files[@]} )); then
    echo "No Markdown files found" >&2
    exit 2
fi
