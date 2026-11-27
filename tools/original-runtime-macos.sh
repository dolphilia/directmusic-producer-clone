#!/bin/bash
set -euo pipefail
umask 077

usage() {
    cat <<'EOF'
Usage:
  tools/original-runtime-macos.sh backup ARCHIVE UTM-5.0.8.dmg [RUNTIME_DIR]
  tools/original-runtime-macos.sh verify ARCHIVE
  tools/original-runtime-macos.sh restore ARCHIVE NEW_RUNTIME_DIR
  tools/original-runtime-macos.sh register-crossover RUNTIME_DIR

Backup uses the registered DMP-53900 and DMP-Research bottle directories,
and Windows.utm in UTM's Documents folder (override with DMP_UTM_VM).
Archive and restore destinations must be new directories with an existing parent.
See docs/development/macos-clean-install.md.
EOF
}

fail() { printf '%s\n' "$*" >&2; exit 1; }
physical_dir() { (cd "$1" && pwd -P); }

new_directory() {
    local path=$1 parent volume mount
    parent=$(dirname "$path")
    [[ -d "$parent" && -w "$parent" ]] || fail "Destination parent must exist and be writable: $parent"
    case "$path" in
        /Volumes/*/*)
            volume=${path#/Volumes/}
            volume=/Volumes/${volume%%/*}
            mount=$(df -P "$parent" | awk 'NR == 2 {for (i = 1; i <= 5; i++) sub(/^[^[:space:]]+[[:space:]]+/, ""); print}')
            [[ "$mount" == "$volume" ]] || fail "Mount $volume before writing."
            ;;
    esac
    [[ ! -e "$path" && ! -L "$path" ]] || fail "Destination already exists: $path"
    mkdir "$path" && physical_dir "$path"
}

check_hash() {
    local file=$1 expected=$2 actual
    [[ -f "$file" ]] || fail "Missing file: $file"
    actual=$(shasum -a 256 "$file" | awk '{print $1}')
    [[ "$actual" == "$expected" ]] || fail "SHA-256 mismatch: $file"
}

bottles=(DMP-53900 DMP-Research)
bottle_registry="$HOME/Library/Application Support/CrossOver/Bottles"
artifacts=(crossover-26.3.0.zip UTM-5.0.8.dmg DMP-53900.zip DMP-Research.zip Windows.utm.zip
           dmp-utm-input.iso dmp-xp-recovery.iso)
producer_hash=fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011
default_runtime=/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime

verify_archive() (
    cd "$1"
    local file
    for file in "${artifacts[@]}"; do
        [[ -f "$file" && ! -L "$file" ]] || fail "Missing archive payload: $file"
    done
    cmp -s <(printf '%s\n' "${artifacts[@]}") <(cut -c67- SHA256SUMS) ||
        fail 'SHA256SUMS is missing or does not describe the restore bundle.'
    shasum -a 256 -c SHA256SUMS
)

require_crossover_closed() {
    if pgrep -iqx 'CrossOver|wineserver|wine|wine64|wine-preloader|wine64-preloader|DMUSProd\.exe'; then
        fail 'Quit DirectMusic Producer and CrossOver and wait for Wine to stop.'
    fi
}

backup() {
    local archive=$1 dmg=$2 runtime=${3:-"$default_runtime"} output name uuid
    local utmctl=/Applications/UTM.app/Contents/MacOS/utmctl
    local vm=${DMP_UTM_VM:-"$HOME/Library/Containers/com.utmapp.UTM/Data/Documents/Windows.utm"}
    [[ "$("$utmctl" version)" == 5.0.8 ]] || fail 'The installed UTM must match the archived UTM 5.0.8 installer.'
    [[ "${vm##*/}" == Windows.utm ]] || fail 'DMP_UTM_VM must point to Windows.utm.'
    uuid=$(/usr/libexec/PlistBuddy -c 'Print :Information:UUID' "$vm/config.plist")
    [[ "$("$utmctl" status "$uuid")" == stopped ]] || fail 'Shut down Windows XP and check that UTM reports stopped.'
    require_crossover_closed
    for name in "${bottles[@]}"; do
        check_hash "$bottle_registry/$name/drive_c/DMP/DMUSProd.exe" "$producer_hash"
    done
    check_hash "$runtime/downloads/crossover-26.3.0.zip" 8688e0848c4e5f79f1cc351cb52d32447da00c6c00cfd3b4bb2d164d44589a26
    check_hash "$runtime/downloads/dmp-utm-input.iso" 253f49dbbf8ae53dd01b392dbc0967a2137374cbc8aab8a24b832323c89fcf5c
    check_hash "$runtime/downloads/dmp-xp-recovery.iso" 91abfb0154035312dced337261a4d701e3672caf6ce96d6b24188ba83e5b571c
    check_hash "$dmg" 7b2d7b2e2a02b3de1757ef19a8f36573e6d9cceae8c8cca0abcbcaa4a852019a

    output=$(new_directory "$archive")
    ditto "$dmg" "$output/UTM-5.0.8.dmg"
    for name in crossover-26.3.0.zip dmp-utm-input.iso dmp-xp-recovery.iso; do
        ditto "$runtime/downloads/$name" "$output/$name"
    done
    for name in "${bottles[@]}"; do
        ditto -c -k --sequesterRsrc --keepParent "$(physical_dir "$bottle_registry/$name")" "$output/$name.zip"
    done
    ditto -c -k --sequesterRsrc --keepParent "$vm" "$output/Windows.utm.zip"
    [[ "$("$utmctl" status "$uuid")" == stopped ]] || fail 'VM state changed during backup. Use another archive after shutdown.'
    require_crossover_closed
    (
        cd "$output"
        shasum -a 256 "${artifacts[@]}" > SHA256SUMS.pending
        shasum -a 256 -c SHA256SUMS.pending
        mv SHA256SUMS.pending SHA256SUMS
    )
}

restore() {
    local archive=$1 target=$2 output name link
    verify_archive "$archive"
    output=$(new_directory "$target")
    mkdir "$output/downloads"
    for name in crossover-26.3.0.zip dmp-utm-input.iso dmp-xp-recovery.iso; do
        ditto "$archive/$name" "$output/downloads/$name"
    done
    ditto -x -k "$output/downloads/crossover-26.3.0.zip" "$output/tools"
    ditto -x -k "$archive/Windows.utm.zip" "$output/vm"
    for name in "${bottles[@]}"; do
        ditto -x -k "$archive/$name.zip" "$output/bottles"
        local bottle="$output/bottles/$name"
        check_hash "$bottle/drive_c/DMP/DMUSProd.exe" "$producer_hash"
        # Z: maps only the restored workspace. Wine can re-detect host devices.
        ln -sfn "$output" "$bottle/dosdevices/z:"
        for link in "$bottle"/dosdevices/*::; do
            if [[ -L "$link" && "$(readlink "$link")" == /dev/* ]]; then
                rm "$link"
            fi
        done
    done
    printf '\nRestored CrossOver: %s\nRestored VM: %s\nUTM installer: %s\n' \
        "$output/tools/CrossOver.app" "$output/vm/Windows.utm" "$(physical_dir "$archive")/UTM-5.0.8.dmg"
}

register_crossover() {
    local output name entry bottle
    output=$(physical_dir "$1")
    require_crossover_closed
    for name in "${bottles[@]}"; do
        entry="$bottle_registry/$name"
        bottle="$output/bottles/$name"
        check_hash "$bottle/drive_c/DMP/DMUSProd.exe" "$producer_hash"
        if [[ -e "$entry" || -L "$entry" ]]; then
            [[ -L "$entry" && "$(readlink "$entry")" == "$bottle" ]] ||
                fail "Bottle entry already points elsewhere: $entry"
        fi
    done
    mkdir -p "$bottle_registry"
    for name in "${bottles[@]}"; do
        if [[ ! -L "$bottle_registry/$name" ]]; then
            ln -s "$output/bottles/$name" "$bottle_registry/$name"
        fi
    done
}

case "${1:-}" in
    --help|-h) usage ;;
    backup) [[ $# == 3 || $# == 4 ]] || fail 'See --help.'; backup "${@:2}" ;;
    verify) [[ $# == 2 ]] || fail 'See --help.'; verify_archive "$2" ;;
    restore) [[ $# == 3 ]] || fail 'See --help.'; restore "$2" "$3" ;;
    register-crossover) [[ $# == 2 ]] || fail 'See --help.'; register_crossover "$2" ;;
    *) usage >&2; exit 1 ;;
esac
