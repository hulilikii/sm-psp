/* Host test for the four vanilla bug fixes; run tools/test_vanilla_bugfixes.sh from the repository root.
 * The script extracts the real functions from src/, so this tests the shipped code. */
#include <stdio.h>
#include <string.h>
#include "ida_types.h"
#include "variables.h"
#include "sm_rtl.h"
#include "funcs.h"
#include "enemy_types.h"
uint8 g_ram[0x20000];
static uint8 rom[0x400000];
const uint8 *g_rom = rom;
static uint8 *R(uint32 a) { return rom + ((((a >> 16) << 15) | (a & 0x7fff)) & 0x3fffff); }
const uint8 *RomPtr(uint32 a) { return R(a); }
static void W(uint32 a, uint16 v) { R(a)[0] = v; R(a)[1] = v >> 8; }
void QueueSfx1_Max6(uint16 a) {}
uint16 PrepareBitAccess(uint16 a) { bitmask = 1 << (a & 7); return a >> 3; }
uint16 SnesDivide(uint16 a, uint8 b) { return b ? a / b : 0xffff; }
uint16 SnesModulus(uint16 a, uint8 b) { return b ? a % b : a; }
uint16 Samus_GetBottom_R18(void) { return 0; }
static int draws, ai_calls;
void LoadBlockToXrayTilemap(uint16 a, uint16 x, uint16 y) { draws++; }
void CallEnemyAi(uint32 ea) { ai_calls++; }
void CallHitboxTouch(uint32 ea) { ai_calls++; }
#include "bugfix_extract.inc"
static int fails;
#define CHECK(c) do { if (!(c)) { if (fails++ < 10) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void test_equip(void) {
  static const uint16 m[6] = {1, 0x20, 4, 0x1000, 2, 8};
  for (int i = 0; i < 6; i++) W(0x82c056 + 2 * i, m[i]);
  for (int set = 0; set < 64; set++)
    for (int start = 0; start < 6; start++) {
      uint16 have = 0;
      for (int i = 0; i < 6; i++) if (set >> i & 1) have |= m[i];
      collected_items = have;
      pausemenu_equipment_category_item = 0xBEEF;
      int want = -1;
      for (int i = start; i < 6; i++) if (set >> i & 1) { want = i; break; }
      uint16 r = EquipmentScreenMoveLowerOnSuitsMisc(start * 2);
      CHECK(want < 0 ? r == 0xFFFF && pausemenu_equipment_category_item == 0xBEEF
                     : r == 0 && pausemenu_equipment_category_item == (want << 8 | 2));
    }
}

static int xray(uint16 hdr, uint16 arg, int picked) {
  memset(g_ram, 0, sizeof(g_ram));
  room_width_in_blocks = 16;
  plm_header_ptr[5] = hdr;
  plm_room_arguments[5] = arg;
  if (picked) item_bit_array[arg >> 3] |= 1 << (arg & 7);
  draws = 0;
  LoadXrayBlocks();
  return draws;
}
static void test_xray(void) {
  CHECK(xray(0xEEDB, 7, 0) == 1);
  CHECK(xray(0xEEDB, 7, 1) == 0);
  CHECK(xray(0xDF89, 7, 0) == 1);
  CHECK(xray(0xDF88, 7, 0) == 0);
  CHECK(xray(0xEEDB, 0x8000, 0) == 1);
  CHECK(xray(0xEEDB, 0xFFFF, 1) == 1);   // junk "picked" bit must be ignored
  CHECK(bitmask == 0);                   // $80:818E is skipped for negative arguments
}

// $90:9921-$9937 with the $9927 patch applied (patch overwrites the CLC at $9934).
static void ref816(uint16 xs, uint16 xss, uint16 *ys, uint16 *yss) {
  unsigned c, a, d12;
  a = xs; c = a & 1; a >>= 1; d12 = a;                     // LDA $0B42 : LSR : STA $12
  a = xss; { unsigned n = a & 1; a = (a >> 1) | (c << 15); c = n; }   // LDA $0B44 : ROR
  c = 0;                                                   // CLC
  a += *yss + c; c = a >> 16; *yss = a;                    // ADC $0B2C : STA $0B2C
  a = *ys;                                                 // LDA $0B2E
  a += d12 + c; *ys = a;                                   // ADC $12 : STA $0B2E
}
static uint32 rnd(void) { static uint32 s = 0x12345678; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static void test_jump(void) {
  static const uint16 base[2][2] = {{4, 0xe000}, {6, 0}};
  static const uint16 edge[] = {0, 1, 2, 3, 0x1fff, 0x2000, 0x7fff, 0x8000, 0xc000, 0xfffe, 0xffff};
  for (int n = 0; n < 1000000; n++) {
    int hj = n & 1;
    uint16 xs = (n & 2) ? edge[rnd() % 11] : rnd() % 8;
    uint16 xss = (n & 4) ? edge[rnd() % 11] : rnd();
    equipped_items = 0x2020 | (hj ? 0x100 : 0);            // gravity suit: no FX lookup
    samus_x_extra_run_speed = xs;
    samus_x_extra_run_subspeed = xss;
    Samus_InitJump();
    uint16 ys = base[hj][0], yss = base[hj][1];
    ref816(xs, xss, &ys, &yss);
    CHECK(samus_y_speed == ys && samus_y_subspeed == yss && samus_y_dir == 1);
  }
  equipped_items = 0x20;                                   // no speed booster: unchanged
  Samus_InitJump();
  CHECK(samus_y_speed == 4 && samus_y_subspeed == 0xe000);
}

static void test_coll(void) {
  W(0xA01000 + 0x30, 0x8023);                              // touch AI of the fake enemy
  for (int multi = 0; multi < 2; multi++)
    for (int contact = 0; contact <= 4; contact++)
      for (int inv = 0; inv <= 96; inv += 48) {
        memset(g_ram, 0, sizeof(g_ram));
        cur_enemy_index = 0;
        EnemyData *E = gEnemyData(0);
        E->enemy_ptr = 0x1000; E->spritemap_pointer = 0x9000; E->bank = 0xA2;
        E->x_pos = E->y_pos = samus_x_pos = samus_y_pos = 100;
        E->x_width = E->y_height = samus_x_radius = samus_y_radius = 8;
        W(0xA29000, 1); W(0xA29008, 0xA000);               // one extended spritemap entry
        W(0xA2A000, 1);                                    // one hitbox
        W(0xA2A002, -8); W(0xA2A004, -8); W(0xA2A006, 8); W(0xA2A008, 8);
        samus_contact_damage_index = contact;
        samus_invincibility_timer = inv;
        ai_calls = 0;
        if (multi) EnemySamusCollHandler_Multibox(); else EnemySamusCollHandler();
        CHECK(ai_calls == (contact || !inv));
        CHECK(samus_invincibility_timer == inv);
      }
}

int main(void) {
  test_equip(); test_xray(); test_jump(); test_coll();
  printf(fails ? "%d FAILURES\n" : "ALL PASS\n", fails);
  return !!fails;
}
