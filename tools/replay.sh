#!/usr/bin/env bash
# replay.sh - plays reproducible battles and compares them with a reference.
#
#   tools/replay.sh record     plays the battles and keeps them as the reference
#   tools/replay.sh check      plays them again and lists the screenshots that changed
#
# Every battle starts from the same seed and the computer plays both sides,
# so an unchanged game gives the same pictures byte for byte. Run "record"
# before a change and "check" after it. The pictures go to build/replays.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."

BATTLES="0-2 0-6 1-2 1-6 2-2 2-6" # campaign-level, one early and one late per campaign
SHOTS=12                          # one every 20 seconds of play, 4 minutes in all
GAME=${TAKEOVER_BUILD_DIR:-build}/game/takeover
OUT=${TAKEOVER_BUILD_DIR:-build}/replays

play() {
    local battle=$1 dir=$2/$1
    local tmp
    tmp=$(mktemp -d)
    mkdir -p "$dir"

    for i in $(seq -w 1 "$SHOTS"); do
        printf 'wait 600\nshot %s/%s.png\n' "$dir" "$i"
    done > "$tmp/script"
    echo quit >> "$tmp/script"

    SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy TAKEOVER_SAVE_DIR="$tmp" \
        "$GAME" --assets assets --data data --script "$tmp/script" --fast --seed 1 --level "$battle" --autoplay \
        > "$dir.log" 2>&1 || echo "$battle crashed, see $dir.log"

    rm -rf "$tmp"
}

play_all() {
    rm -rf "$1"

    for battle in $BATTLES; do
        play "$battle" "$1" &
    done

    wait
}

case ${1:-} in
record)
    play_all "$OUT/reference"
    echo "Reference recorded in $OUT/reference"
    ;;
check)
    play_all "$OUT/latest"
    changed=0

    for shot in "$OUT"/reference/*/*.png; do
        if ! cmp -s "$shot" "$OUT/latest/${shot#"$OUT"/reference/}"; then
            echo "changed ${shot#"$OUT"/reference/}"
            changed=1
        fi
    done

    [ "$changed" = 0 ] && echo "No change"
    exit "$changed"
    ;;
*)
    echo "usage: tools/replay.sh record|check" >&2
    exit 2
    ;;
esac
