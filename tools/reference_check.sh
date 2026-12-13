#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 3 ]]; then
    echo "usage: reference_check.sh JOLTEON PYTHON FILE..." >&2
    exit 2
fi

jolteon=$1
python=$2
shift 2
tools_dir=$(cd "$(dirname "$0")" && pwd)
status=0

for file in "$@"; do
    if ! reference=$("$python" "$tools_dir/reference_dump.py" "$file" 2>&1); then
        if [[ $reference == *"Unexpected compressed timestamp header found"* ]]; then
            echo "$file: skipped, the reference decoder does not read compressed timestamps"
            continue
        fi
        echo "$file: the reference decoder failed: $reference"
        status=1
        continue
    fi
    if ! ours=$("$jolteon" dump --canonical --show-serial "$file" 2>&1); then
        echo "$file: jolteon failed: $ours"
        status=1
        continue
    fi
    ours=$(sed -E 's/\\x[89a-f][0-9a-f]//g' <<<"$ours")
    if [[ $ours == "$reference" ]]; then
        echo "$file: agrees on $(grep -c '^message' <<<"$ours") messages"
    else
        echo "$file: differs (< jolteon, > reference)"
        diff <(printf '%s\n' "$ours") <(printf '%s\n' "$reference") | head -n 20 || true
        status=1
    fi
done

exit "$status"
