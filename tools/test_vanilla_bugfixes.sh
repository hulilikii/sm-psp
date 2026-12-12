#!/bin/sh
# Host test for the equipment menu, x-ray, speed booster jump and screw attack i-frame fixes.
# Run from the repository root.
set -e
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
# $1 = file, $2 = function name: print the definition up to its closing brace.
fn() { awk -v n="$2" '$0 ~ "^[A-Za-z0-9_]+ " n "\\(.*\\{" { p = 1 } p { print } p && /^}/ { exit }' "$1"; }
{
  grep -h '^#define kEquipmentBitmasks_Suits ' src/sm_82.c
  grep -h '^#define kXrayBlockDrawingInstrs ' src/sm_84.c
  fn src/sm_82.c EquipmentScreenMoveLowerOnSuitsMisc
  fn src/sm_84.c CalculatePlmBlockCoords
  fn src/sm_84.c LoadXrayBlocks
  fn src/sm_90.c Samus_InitJump
  fn src/sm_a0.c EnemySamusCollHandler_Multibox
  fn src/sm_a0.c EnemySamusCollHandler
} > "$D/bugfix_extract.inc"
${CC:-cc} -O2 -w -fno-strict-aliasing -iquote . -iquote src -iquote "$D" -DSM_PSP_LOG=0 \
  -o "$D/test" tools/test_vanilla_bugfixes.c
"$D/test"
