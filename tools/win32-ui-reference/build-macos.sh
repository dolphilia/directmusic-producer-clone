#!/bin/sh
set -eu

if [ "$#" -ne 2 ]; then
    echo "Usage: $0 <LLVM-MinGW bin directory> <output directory>" >&2
    exit 2
fi

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
tool_dir=$(CDPATH='' cd -- "$1" && pwd)
mkdir -p "$2"
output_dir=$(CDPATH='' cd -- "$2" && pwd)
stage=$(mktemp -d "$output_dir/.win32-ui.XXXXXXXX")
trap 'rm -rf "$stage"' EXIT
mkdir "$stage/cd"

"$tool_dir/i686-w64-mingw32-windres" -O res \
    "$source_dir/gallery.rc" "$stage/gallery.res"
"$tool_dir/i686-w64-mingw32-clang" -std=c11 -Wall -Wextra -Werror -march=i486 \
    -O2 -ffreestanding -fno-stack-protector -nostdlib \
    -Wl,--subsystem,windows:4.0,--major-os-version,4,--minor-os-version,0,-e,_start,--no-insert-timestamp \
    -o "$stage/cd/WIN32UI.EXE" "$source_dir/gallery.c" "$source_dir/workspace.c" "$stage/gallery.res" \
    -lcomctl32 -lcomdlg32 -luser32 -lgdi32 -lkernel32
hdiutil makehybrid -iso -joliet -default-volume-name WIN32UI \
    -o "$stage/win32-ui-reference.iso" "$stage/cd"
mv "$stage/cd/WIN32UI.EXE" "$stage/win32-ui-reference.iso" "$output_dir/"
