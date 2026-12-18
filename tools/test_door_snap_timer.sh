#!/bin/sh
# Host test for the escape timer overlay (psp_renderer.c: the timer block, ComposeQuad, DrawTimerOverlay). Run from the repository root.
set -e
R=src/psp/psp_renderer.c
a=$(grep -n '^/\* ---- Escape timer overlay: the original size' $R | cut -d: -f1)
b=$(grep -n '^/\* Builds the sprite list in precedence order' $R | cut -d: -f1)
sed -n "${a},$((b-1))p" $R > /tmp/timer_overlay.inc
for f in ComposeQuad DrawTimerOverlay; do
  awk -v f="$f" '$0 ~ "^static void " f "\\(" {p=1} p {print} p && /^}/ {exit}' $R > /tmp/timer_$f.inc
  test -s /tmp/timer_$f.inc
done
awk '/^static inline int TmrFloorDiv\(/ {p=1} p {print} p && /^}/ {exit}' $R > /tmp/timer_TmrFloorDiv.inc
test -s /tmp/timer_TmrFloorDiv.inc
${CC:-cc} -O2 -Wall -Wextra -Wno-unused-function -Wno-unused-variable -I. -o /tmp/test_door_snap_timer tools/test_door_snap_timer.c -lm
/tmp/test_door_snap_timer
