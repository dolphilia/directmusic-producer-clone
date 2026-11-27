#!/bin/bash
set -euo pipefail

fail() { printf '%s\n' "$*" >&2; exit 1; }

if [[ ${1:-} == --help ]]; then
    printf '%s\n' 'Usage: tools/setup-macos.sh [macos-debug|macos-release] [new-build-directory]'
    exit 0
fi

[[ $# -le 2 ]] || fail 'Use --help for usage.'
preset=${1:-macos-debug}
case "$preset" in
    macos-debug) config=Debug ;;
    macos-release) config=Release ;;
    *) fail "Unknown preset: $preset" ;;
esac

[[ "$(uname -s):$(uname -m)" == Darwin:arm64 ]] || fail 'Open a native Apple Silicon macOS terminal.'
xcrun --sdk macosx --show-sdk-path >/dev/null || fail 'Install or select Xcode Command Line Tools.'
for tool in git cmake ninja ctest; do
    command -v "$tool" >/dev/null || fail "Missing $tool. See docs/development/macos-clean-install.md."
done

repo=$(cd "$(dirname "$0")/.." && pwd -P)
cd "$repo"
build_dir=${2:-"$repo/build/$preset-setup"}
if [[ $# -lt 2 ]]; then
    mkdir -p "$repo/build"
fi
parent=$(dirname "$build_dir")
[[ -d "$parent" && -w "$parent" ]] || fail "Build parent must exist and be writable: $parent"
case "$build_dir" in
    /Volumes/*/*)
        volume=${build_dir#/Volumes/}
        volume=/Volumes/${volume%%/*}
        mount=$(df -P "$parent" | awk 'NR == 2 {for (i = 1; i <= 5; i++) sub(/^[^[:space:]]+[[:space:]]+/, ""); print}')
        [[ "$mount" == "$volume" ]] || fail "Mount $volume before building."
        ;;
esac
build_dir="$(cd "$parent" && pwd -P)/$(basename "$build_dir")"
[[ ! -e "$build_dir" && ! -L "$build_dir" ]] || fail "Select a new build directory: $build_dir"

if [[ -e third_party/JUCE/.git ]]; then
    [[ "$(git -C third_party/JUCE rev-parse HEAD)" == "$(git rev-parse HEAD:third_party/JUCE)" ]] ||
        fail 'The existing JUCE checkout differs from the recorded commit. Inspect it before updating.'
    [[ -z "$(git -C third_party/JUCE status --porcelain)" ]] || fail 'The existing JUCE checkout has local edits.'
fi
git submodule update --init --recursive -- third_party/JUCE

mkdir "$build_dir"
cmake --preset "$preset" -B "$build_dir" -DPRODUCER_BUILD_DESKTOP=ON -DBUILD_TESTING=ON
cmake --build "$build_dir" --parallel "${PRODUCER_BUILD_JOBS:-4}"
ctest --test-dir "$build_dir" --output-on-failure --no-tests=error

printf '\n%s\n' "$build_dir/apps/desktop/producer_desktop_artefacts/$config/DirectMusic Producer.app"
