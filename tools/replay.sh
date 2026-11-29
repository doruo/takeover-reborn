#!/usr/bin/env bash
# replay.sh - plays reproducible games and compares them with a reference.
#
#   tools/replay.sh record     plays the games and keeps them as the reference
#   tools/replay.sh check      plays them again and lists the screenshots that changed
#
# Every game starts from the same seed, so an unchanged game gives the same
# pictures byte for byte. Run "record" before a change and "check" after it.
# The pictures go to build/replays.
#
# Two kinds of games are played.
#   * battles where the computer plays both sides, for the simulation,
#   * the scripts of tools/replays, which click and drag like a player. The
#     first line of a script gives the options of the game, "# --level 0-0".
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")/.."

BATTLES="0-2 0-6 1-2 1-6 2-2 2-6" # campaign-level, one early and one late per campaign
SHOTS=12                          # one every 20 seconds of play, 4 minutes in all
GAME=${TAKEOVER_BUILD_DIR:-build}/game/takeover
OUT=${TAKEOVER_BUILD_DIR:-build}/replays

if [ ! -x "$GAME" ]; then
    echo "replay.sh: no game at $GAME, build it first" >&2
    exit 2
fi

# play NAME SCRIPT OUT [OPTIONS] - plays SCRIPT, its screenshots go to OUT/NAME.
play() {
    local name=$1 script=$2 dir=$3/$1
    shift 3
    local tmp
    tmp=$(mktemp -d)
    mkdir -p "$dir"
    sed "s|^shot |shot $dir/|" "$script" > "$tmp/script"

    SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy TAKEOVER_SAVE_DIR="$tmp" \
        "$GAME" --assets assets --data data --script "$tmp/script" --fast --seed 1 "$@" \
        > "$dir.log" 2>&1 || echo "$name crashed, see $dir.log"

    rm -rf "$tmp"
}

play_all() {
    local out=$1 battleScript script
    rm -rf "$out"
    mkdir -p "$out"
    battleScript=$(mktemp)

    for i in $(seq -w 1 "$SHOTS"); do
        printf 'wait 600\nshot %s.png\n' "$i"
    done > "$battleScript"
    echo quit >> "$battleScript"

    for battle in $BATTLES; do
        play "$battle" "$battleScript" "$out" --level "$battle" --autoplay &
    done

    for script in tools/replays/*.txt; do
        # shellcheck disable=SC2046 # the options are words
        play "$(basename "$script" .txt)" "$script" "$out" $(head -1 "$script" | sed 's/^# *//') &
    done

    wait
    rm -f "$battleScript"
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
