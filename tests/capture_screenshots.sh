#!/usr/bin/env bash
#
# CSE233 Operating Systems - Round-Robin Racing Game
# Regenerate tests/screenshots/ as real captures of a real terminal.
#
# Usage: ./tests/capture_screenshots.sh
#
# Each image is a screenshot of an xfce4-terminal window running the program
# under a virtual X server (Xvfb), grabbed with xwd and converted to PNG by
# tests/xwd2png.py. The exact command each window ran is the matching script
# in tests/captures/, so every image can be reproduced and every image can be
# traced back to the command that produced it. The last item is a short
# recording, assembled from frames captured the same way, that shows the
# round-robin grant order turn by turn.
#
# Needs: Xvfb, xfce4-terminal, xdotool, xwd (x11-apps), ffmpeg, python3 with
# Pillow. All of them are only needed for regenerating the images; building and
# testing the program needs none of them.

set -u

cd "$(dirname "$0")/.." || exit 1

OUT=tests/screenshots
CAPTURES=tests/captures
DISP=${CAPTURE_DISPLAY:-:97}
GEOM=152x46
SCREEN=1270x790
WORK=$(mktemp -d)
FRAMES=$WORK/frames

for tool in Xvfb xfce4-terminal xdotool xwd python3; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "error: $tool is not installed; it is only needed to regenerate the screenshots" >&2
        exit 1
    fi
done

mkdir -p "$OUT"
chmod +x "$CAPTURES"/*.sh

Xvfb "$DISP" -screen 0 "${SCREEN}x24" >"$WORK/xvfb.log" 2>&1 &
XVFB_PID=$!
trap 'kill "$XVFB_PID" 2>/dev/null' EXIT
sleep 1.5

export DISPLAY=$DISP

stop_terminal() {
    pkill -f "xfce4-terminal" >/dev/null 2>&1
    pkill -f "$CAPTURES/" >/dev/null 2>&1
    sleep 0.4
}

# capture_window <png> <seconds> <runner>
capture_window() {
    local png=$1 delay=$2 runner=$3
    local wid

    xfce4-terminal --geometry="$GEOM" --hide-menubar --hide-toolbar \
        --title=race --disable-server \
        -e "bash $runner" >"$WORK/terminal.log" 2>&1 &
    sleep "$delay"

    wid=$(xdotool search --name '^race$' 2>/dev/null | head -1)
    if [ -n "${wid:-}" ]; then
        xwd -id "$wid" -silent >"$WORK/capture.xwd" 2>/dev/null
    else
        xwd -root -silent >"$WORK/capture.xwd" 2>/dev/null
    fi
    python3 tests/xwd2png.py "$WORK/capture.xwd" "$OUT/$png"
    echo "  captured $OUT/$png from $(basename "$runner")"
    stop_terminal
}

echo "capturing real terminal sessions (${SCREEN}, xfce4-terminal under Xvfb ${DISP})"

capture_window 01_configuration.png    2  "$CAPTURES/01_configuration.sh"
capture_window 02_race_in_progress.png 6  "$CAPTURES/02_race_in_progress.sh"
capture_window 03_winner_and_order.png 16 "$CAPTURES/03_winner_and_order.sh"
capture_window 04_verbose_turns.png    2  "$CAPTURES/04_verbose_turns.sh"
capture_window 05_live_animation.png   9  "$CAPTURES/05_live_animation.sh"
capture_window 06_weather_change.png   8  "$CAPTURES/06_weather_change.sh"

# ---- the recording: frames of the animated verbose race, then ffmpeg ----
if command -v ffmpeg >/dev/null 2>&1; then
    echo "recording the round-robin order"
    mkdir -p "$FRAMES"
    xfce4-terminal --geometry="$GEOM" --hide-menubar --hide-toolbar \
        --title=race --disable-server \
        -e "bash $CAPTURES/07_round_robin.sh" >"$WORK/terminal.log" 2>&1 &
    sleep 2
    wid=$(xdotool search --name '^race$' 2>/dev/null | head -1)
    for n in $(seq -w 1 24); do
        if [ -n "${wid:-}" ]; then
            xwd -id "$wid" -silent >"$WORK/frame.xwd" 2>/dev/null
        else
            xwd -root -silent >"$WORK/frame.xwd" 2>/dev/null
        fi
        python3 tests/xwd2png.py "$WORK/frame.xwd" "$FRAMES/frame$n.png"
        sleep 0.45
    done
    stop_terminal
    ffmpeg -loglevel error -y -framerate 2 -i "$FRAMES/frame%02d.png" \
        -c:v libx264 -pix_fmt yuv420p -crf 28 -movflags +faststart \
        "$OUT/07_round_robin.mp4" && echo "  wrote $OUT/07_round_robin.mp4"
else
    echo "  ffmpeg not installed: skipped the recording"
fi

rm -rf "$WORK"
echo "done"
