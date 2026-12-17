#!/bin/sh
# Host test for the escape timer separation (psp_renderer.c: TmrFinish, the OAM notes). Run from the repository root.
set -e
R=src/psp/psp_renderer.c
a=$(grep -n '^/\* ---- Escape timer above the door slide (SM_PSP_DOOR_SNAP)' $R | cut -d: -f1)
b=$(grep -n '^/\* Builds the sprite list in precedence order' $R | cut -d: -f1)
sed -n "${a},$((b-1))p" $R > /tmp/door_snap_timer.inc
${CC:-cc} -O2 -Wall -Wextra -Wno-unused-function -Wno-unused-variable -I. -o /tmp/test_door_snap_timer tools/test_door_snap_timer.c
/tmp/test_door_snap_timer
