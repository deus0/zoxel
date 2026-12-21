# Shared Markdown heading and fence detection.
atx_heading='^ {0,3}(#{1,6})[[:blank:]]+(.*)$'
setext_heading='^ {0,3}(=+|-+)[[:blank:]]*$'

skip_fence() {
    local marks opening='^ *(`{3,}|~{3,})(.*)$'
    if [[ $1 =~ $opening ]]; then
        marks=${BASH_REMATCH[1]}
        if [[ -z $fence ]]; then
            fence=$marks
        elif [[ $marks == "$fence"* && ${BASH_REMATCH[2]} != *[![:blank:]]* ]]; then
            fence=
        fi
        return 0
    fi
    [[ -n $fence ]]
}
