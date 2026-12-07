#!/bin/sh
set -eu

source_bundle=$1
shift
scratch=$(mktemp -d /private/tmp/producer-panel-test.XXXXXX)
trap 'rm -rf "$scratch"' EXIT
trap 'exit 1' HUP INT TERM

# The bundle may have been built on a volume that LaunchServices cannot open.
bundle="$scratch/${source_bundle##*/}"
ditto "$source_bundle" "$bundle"
codesign --force --sign - "$bundle"

output="$scratch/stdout"
errors="$scratch/stderr"
: >"$output"
: >"$errors"
status=0
/usr/bin/open -n -W --stdout "$output" --stderr "$errors" "$bundle" --args --self-test "$@" || status=$?
cat "$output"
cat "$errors" >&2
[ "$status" -eq 0 ] || exit "$status"

# open reports launch errors. The app reports success after the full test and teardown.
if ! /usr/bin/grep -Fxq 'Desktop panel self-test passed' "$output"; then
    printf '%s\n' 'The macOS desktop panel self-test did not complete.' >&2
    exit 1
fi
