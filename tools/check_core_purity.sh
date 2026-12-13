#!/bin/sh
set -eu

status=0

check_module() {
    module=$1
    allowed=$2
    dir="src/jolteon/$module"
    [ -d "$dir" ] || return 0

    includes=$(grep -rnE '^[[:space:]]*#[[:space:]]*include' "$dir" || true)
    [ -n "$includes" ] || return 0

    outside=$(printf '%s\n' "$includes" \
        | grep -vE "#[[:space:]]*include[[:space:]]*(<[a-z_0-9]+>|\"jolteon/($allowed)/[a-z_0-9/]+\.h\")" || true)
    io=$(printf '%s\n' "$includes" \
        | grep -E '#[[:space:]]*include[[:space:]]*<(cstdio|filesystem|fstream|future|iostream|thread)>' || true)

    if [ -n "$outside$io" ]; then
        echo "$module may include the standard library and jolteon/{$allowed} only, and no I/O or thread header:" >&2
        printf '%s\n' "$outside" "$io" | grep -v '^$' | sed 's/^/  /' >&2
        status=1
    fi
}

check_module support 'support'
check_module fit 'fit|support'
check_module profile 'profile'
check_module activity 'activity|fit|profile|support'
check_module metrics 'metrics|activity|fit|profile|support'

exit "$status"
