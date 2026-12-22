#!/usr/bin/env bash
# Called by sim.sh inside a virtual display. The window is sized so the radio screen is drawn 1:1.
set -euo pipefail
OX=8; OY=136   # where the simulator draws the radio screen in its window
cd "$B"   # it writes imgui.ini to the current folder
"$B/simu" --width "$WW" --height "$WH" --storage "$SD" --settings "$SD" > "$B/run.log" 2>&1 &
PID=$!; trap 'kill $PID 2>/dev/null || true' EXIT
WIN=$(xdotool search --sync --onlyvisible --name "EdgeTx Simu" | head -1)
xdotool windowmove "$WIN" 0 0; xdotool windowfocus "$WIN" || true
at() { xdotool mousemove $((OX + $1)) $((OY + $2)); sleep 0.1; }
sleep 3
for step in "$@"; do
  kill -0 $PID 2>/dev/null || { echo "Simulator stopped. Last log lines:"; tail -20 "$B/run.log"; exit 1; }
  arg="${step#*:}"; IFS=, read -r a b c d <<< "$arg"
  case "$step" in
    tap:*)  at "$a" "$b"; xdotool mousedown 1; sleep 0.15; xdotool mouseup 1; sleep 0.6 ;;
    hold:*) at "$a" "$b"; xdotool mousedown 1; sleep 1.2; xdotool mouseup 1; sleep 0.6 ;;
    drag:*) at "$a" "$b"; xdotool mousedown 1
            for i in 1 2 3 4 5 6 7 8 9 10; do xdotool mousemove $((OX + a + (c - a) * i / 10)) $((OY + b + (d - b) * i / 10)); sleep 0.04; done
            xdotool mouseup 1; sleep 0.8 ;;
    key:*)  xdotool keydown "$arg"; sleep 0.15; xdotool keyup "$arg"; sleep 0.6 ;;
    wait:*) sleep "$arg" ;;
    shot:*) import -window root -crop "${W}x${H}+${OX}+${OY}" +repage "$SHOTS/$arg.png"; echo "$SHOTS/$arg.png" ;;
    *) echo "Unknown step: $step"; exit 1 ;;
  esac
done
