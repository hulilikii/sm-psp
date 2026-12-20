// PLMs
#include "ida_types.h"
#include "variables.h"
#include "sm_rtl.h"
#include "funcs.h"
#include "src/psp/psp_renderer.h"
#include "psp/psp_log.h"


#define kGoldenTorizoPalette1 ((unaligned_uint16*)RomFixedPtr(0x848032))
#define kGoldenTorizoPalette2 ((unaligned_uint16*)RomFixedPtr(0x848132))
#define kXrayBlockDrawingInstrs ((unaligned_uint16*)RomFixedPtr(0x84839d))
#define kGrayDoorPreInstrs ((unaligned_uint16*)RomFixedPtr(0x84be4b))
#define kDowardGatePlmListPtrs ((unaligned_uint16*)RomFixedPtr(0x84c70a))
#define kDowardGateLeftBlockBts ((unaligned_uint16*)RomFixedPtr(0x84c71a))
#define kDowardGateRightBlockBts ((unaligned_uint16*)RomFixedPtr(0x84c72a))
#define kUpwardGatePlmListPtrs ((unaligned_uint16*)RomFixedPtr(0x84c764))
#define kUpwardGateLeftBlockBts ((unaligned_uint16*)RomFixedPtr(0x84c774))
#define kUpwardGateRightBlockBts ((unaligned_uint16*)RomFixedPtr(0x84c784))
#define off_84DB28 ((unaligned_uint16*)RomFixedPtr(0x84db28))
#define off_84E05F ((unaligned_uint16*)RomFixedPtr(0x84e05f))
#define off_84E077 ((unaligned_uint16*)RomFixedPtr(0x84e077))
#define fnPlmPreInstr_Empty4 0x848AA6
#define kPlmVramAddresses ((unaligned_uint16*)RomFixedPtr(0x8487cd))
#define kPlmTileDataOffs ((unaligned_uint16*)RomFixedPtr(0x8487d5))
#define kPlmStartingTileNumber ((unaligned_uint16*)RomFixedPtr(0x8487dd))

void CallPlmPreInstr(uint32 ea, uint16 k);
const uint8 *CallPlmInstr(uint32 ea, const uint8 *j, uint16 k);
uint8 CallPlmHeaderFunc(uint32 ea, uint16 j);
const uint8 *PlmInstr_LoadItemPlmGfx(const uint8 *plmp, uint16 k);

void SetGoldenTorizoPalette(uint16 a) {  // 0x848000
  int16 v1;

  v1 = HIBYTE(a) & 0x78;
  if ((v1 & 0x40) != 0)
    v1 = 56;
  uint16 v2 = (4 * v1) | 0x1E;
  for (int i = 30; i >= 0; i -= 2) {
    int v4 = v2 >> 1;
    int v5 = i >> 1;
    palette_buffer[v5 + 160] = kGoldenTorizoPalette2[v4];
    palette_buffer[v5 + 144] = kGoldenTorizoPalette1[v4];
    v2 -= 2;
  }
}

void LoadRoomPlmGfx(void) {  // 0x848232
  plm_item_gfx_index = 0;
  int v0 = 0;
  do {
    if (plm_item_gfx_ptrs[v0 >> 1]) // bugfix
      PlmInstr_LoadItemPlmGfx(RomPtr_84(plm_item_gfx_ptrs[v0 >> 1]), v0);
    v0 += 2;
  } while (v0 != 8);
}

void ClearSoundsWhenGoingThroughDoor(void) {  // 0x848250
  CallSomeSamusCode(0x1D);
}

void UNUSED_sub_848258(void) {  // 0x848258
  if (samus_movement_type << 8 == 768 || samus_movement_type << 8 == 5120)
    QueueSfx1_Max15(0x32);
}

void PlaySpinJumpSoundIfSpinJumping(void) {  // 0x848270
  CallSomeSamusCode(0x1C);
}

void UNUSED_sub_848278(void) {  // 0x848278
  if (samus_movement_type << 8 == 768 || samus_movement_type << 8 == 5120)
    QueueSfx1_Max15(0x30);
}

void CalculatePlmBlockCoords(uint16 k) {  // 0x848290
  uint16 t = plm_block_indices[k >> 1] >> 1;
  plm_y_block = SnesDivide(t, room_width_in_blocks);
  plm_x_block = SnesModulus(t, room_width_in_blocks);
}

void WriteLevelDataBlockTypeAndBts(uint16 k, uint16 a) {  // 0x8482B4
  uint8 *v2 = &g_ram[0x10000 + k];
  v2[3] = HIBYTE(a) | v2[3] & 0xF;
  BTS[k >> 1] = a;
}

void WriteRowOfLevelDataBlockAndBTS(uint16 k, uint16 arg0, uint16 arg1, uint16 arg2) {  // 0x8482D6
  uint16 v2 = plm_block_indices[k >> 1];
  uint16 v8 = v2 >> 1;
  for (int i = 0; i < arg2; i++) {
    level_data[(v2 + i * 2) >> 1] = arg0;
    BTS[v8 + i] = arg1;
  }
}

void LoadXrayBlocks(void) {  // 0x84831A
  for (int i = 78; i >= 0; i -= 2) {
    int v1 = i >> 1;
    if (plm_header_ptr[v1] >= FUNC16(PlmPreInstr_GotoLinkIfTriggered)) {
      uint16 arg = plm_room_arguments[v1];
      // $84:8331 bugfix: a negative room argument (respawning PLM) has no item bit; draw it without the lookup.
      if ((arg & 0x8000) == 0) {
        uint16 idx = PrepareBitAccess(arg);
        if (item_bit_array[idx] & bitmask)
          continue;
      }
      CalculatePlmBlockCoords(i);
      const uint8 *v3 = RomPtr_84(kXrayBlockDrawingInstrs[plm_variables[v1] >> 1]);
      LoadBlockToXrayTilemap(GET_WORD(v3 + 2) & 0xFFF, plm_x_block, plm_y_block);
    }
  }
  RoomDefRoomstate *RS = get_RoomDefRoomstate(roomdefroomstate_ptr);
  if (RS->xray_special_casing_ptr) {
    const XraySpecialCasing *p = (const XraySpecialCasing *)RomPtr_8F(RS->xray_special_casing_ptr);
    for (; p->x_block || p->y_block; p++)
      LoadBlockToXrayTilemap(p->level_data_block, p->x_block, p->y_block);
  }
}

void EnablePLMs(void) {  // 0x8483AD
  plm_flag |= 0x8000;
}

void DisablePLMs(void) {  // 0x8483B8
  plm_flag &= ~0x8000;
}

void ClearPLMs(void) {  // 0x8483C3
  for (int i = 78; i >= 0; i -= 2)
    plm_header_ptr[i >> 1] = 0;
  plm_item_gfx_index = 0;
}

void SpawnHardcodedPlm(SpawnHardcodedPlmArgs p) {  // 0x8483D7
  SpawnHardcodedPlmArgs *pp = &p;
  
  uint16 v1 = 78;
  while (plm_header_ptr[v1 >> 1]) {
    v1 -= 2;
    if ((v1 & 0x8000) != 0) {
      return;
    }
  }
  uint16 prod = Mult8x8(pp->field_1, room_width_in_blocks);
  plm_block_indices[v1 >> 1] = 2 * (prod + pp->field_0);
  uint16 v3 = pp->field_2;
  plm_header_ptr[v1 >> 1] = v3;
  int v4 = v1 >> 1;
  plm_room_arguments[v4] = 0;
  plm_variables[v4] = 0;
  plm_pre_instrs[v4] = 0x8469;
  PlmHeader_Size4 *PH = get_PlmHeader_Size4(v3);
  plm_instr_list_ptrs[v4] = PH->instr_list_ptr;
  plm_instruction_timer[v4] = 1;
  plm_instruction_draw_ptr[v4] = addr_kDefaultPlmDrawInstruction;
  plm_timers[v4] = 0;
  plm_id = v1;
  CallPlmHeaderFunc(PH->func_ptr | 0x840000, v1);
}

void SpawnRoomPLM(uint16 k) {  // 0x84846A
  RoomPlmEntry *rpe;
  int16 x_block;

  uint16 v1 = 78;
  while (plm_header_ptr[v1 >> 1]) {
    v1 -= 2;
    if ((v1 & 0x8000) != 0)
      return;
  }
  rpe = (k == 0x12) ? (RoomPlmEntry *)(g_ram + 0x12) : get_RoomPlmEntry(k);
  uint16 prod = Mult8x8(rpe->y_block, room_width_in_blocks);
  x_block = rpe->x_block;
  int v4 = v1 >> 1;
  plm_block_indices[v4] = 2 * (prod + x_block);
  plm_room_arguments[v4] = rpe->plm_room_argument;
  uint16 pp = rpe->plm_header_ptr_;
  plm_header_ptr[v4] = rpe->plm_header_ptr_;
  plm_variables[v4] = 0;
  plm_pre_instrs[v4] = FUNC16(PlmPreInstr_Empty2);
  PlmHeader_Size4 *PH = get_PlmHeader_Size4(pp);
  plm_instr_list_ptrs[v4] = PH->instr_list_ptr;
  plm_instruction_timer[v4] = 1;
  plm_instruction_draw_ptr[v4] = addr_kDefaultPlmDrawInstruction;
  plm_timers[v4] = 0;
  plm_id = v1;
  
  CallPlmHeaderFunc(PH->func_ptr | 0x840000, v1);
}

void PlmPreInstr_Empty2(void) {  // 0x8484E6
  ;
}

// returns bit 0 set if carry, 0x40 if ovf
uint8 SpawnPLM(uint16 a) {  // 0x8484E7
  uint16 v1 = 78;
  while (plm_header_ptr[v1 >> 1]) {
    v1 -= 2;
    if ((v1 & 0x8000) != 0)
      return 0;
  }
  int v3 = v1 >> 1;
  plm_block_indices[v3] = 2 * cur_block_index;
  plm_header_ptr[v3] = a;
  plm_pre_instrs[v3] = FUNC16(PlmPreInstr_Empty3);
  PlmHeader_Size4 *PH = get_PlmHeader_Size4(a);
  plm_instr_list_ptrs[v3] = PH->instr_list_ptr;
  plm_instruction_timer[v3] = 1;
  plm_instruction_draw_ptr[v3] = addr_kDefaultPlmDrawInstruction;
  plm_timers[v3] = 0;
  plm_room_arguments[v3] = 0;
  plm_variables[v3] = 0;
  plm_id = v1;
  return CallPlmHeaderFunc(PH->func_ptr | 0x840000, v1);
}

CoroutineRet PlmHandler_Async(void) {  // 0x8485B4
  COROUTINE_BEGIN(coroutine_state_2, 0);
  if ((plm_flag & 0x8000) == 0)
    return kCoroutineNone;
  plm_draw_tilemap_index = 0;
  for (plm_id = 78; (plm_id & 0x8000) == 0; plm_id -= 2) {
    if (!plm_header_ptr[plm_id >> 1])
      continue;
    CallPlmPreInstr(plm_pre_instrs[plm_id >> 1] | 0x840000, plm_id);
    if (--plm_instruction_timer[plm_id >> 1])
      continue;
    const uint8 *base = RomBankBase(0x84), *v5;
    v5 = base + plm_instr_list_ptrs[plm_id >> 1];
    while (1) {
      if ((GET_WORD(v5) & 0x8000) == 0)
        break;
      v5 = CallPlmInstr(GET_WORD(v5) | 0x840000, v5 + 2, plm_id);
      if (!v5)
        goto NEXT_PLM;
      if ((uintptr_t)v5 < 0x10000)
        v5 = base + (uintptr_t)v5;
      // If the plm handler wanted to display a message, then display it.
      if (queued_message_box_index != 0) {
        plm_instr_list_ptrs[plm_id >> 1] = v5 - base;
        COROUTINE_AWAIT(1, DisplayMessageBox_Async(queued_message_box_index));
        queued_message_box_index = 0;
        base = RomBankBase(0x84);
        v5 = base + plm_instr_list_ptrs[plm_id >> 1];
      }
    }
    int v7;
    v7 = plm_id >> 1;
    plm_instruction_timer[v7] = GET_WORD(v5);
    plm_instruction_draw_ptr[v7] = GET_WORD(v5 + 2);
    plm_instr_list_ptrs[v7] = v5 + 4 - base;
    ProcessPlmDrawInstruction(plm_id);
    CalculatePlmBlockCoords(plm_id);
    DrawPlm(plm_id);
NEXT_PLM:;
  }
  plm_id = 0;
  COROUTINE_END(0);
}

static inline uint8 *RomPtr_84orRAM(uint16_t addr) {
  if (addr & 0x8000) {
    return (uint8*)RomPtr(0x840000 | addr);
  } else {
    assert(addr < 0x2000);
    return RomPtr_RAM(addr);
  }
}

#if SM_PSP_GE_GLOW
// Glow emitters: the door caps in view, as boxes in picture pixels (the 256 x 224 scene; read only).
//  - Coloured doors (setup 0x84C7B1: orange / red / green / yellow, in the room's PLM list) and opening blue doors (0x84C7BB, spawned
//    when a blue door is shot): from each PLM's current draw instruction (same walk as ProcessPlmDrawInstruction). Grey doors
//    (0x84C794) only while they show the blue cap frame: the flash of a cleared grey door ($84:BE8C, BEF5, BF5E, BFC7, BA9B).
//    A hit red door flashes with the same frames, and glows blue for them.
//  - Closed blue doors are not PLMs: the room's level data holds the cap as a block of type 0xC with BTS 0x40..0x43 (0x40 left,
//    0x41 right, as PlmInstr_MoveUpAndMakeBlueDoorFacing* writes them) followed by continuation blocks: type 0xD below it for the
//    left / right caps (0xD0FF, 0xD0FE, 0xD0FD: sub_84D7EF), type 0x5 to its right for the up / down ones. At most 4 blocks.
int PspGlow_DoorBoxes(PspGlowBox *out, uint8_t *classes, int max) {
  const int w = room_width_in_blocks, h = room_height_in_blocks, cx = layer1_x_pos, cy = layer1_y_pos;
  int n = 0;
  if (w <= 0 || w > 0x100 || h <= 0 || h > 0x100)
    return 0;
  if (area_index == 6)  // Ceres Station: its door caps do not glow
    return 0;
  for (int i = 0; i < 40 && n < max; i++) {
    const uint16 hdr = plm_header_ptr[i];
    if (!(hdr & 0x8000))
      continue;
    const uint16 setup = GET_WORD(RomPtr_84(hdr));
    const uint16 dp = plm_instruction_draw_ptr[i];
    const bool blue_cap = dp == 0xA9B3 || dp == 0xA9EF || dp == 0xAA2B || dp == 0xAA67;  // left, right, up, down
    const bool colored = setup == (fnPlmSetup_Door_Colored & 0xFFFF);
    const bool grey_flash = setup == (fnPlmSetup_C794_GreyDoor & 0xFFFF) && blue_cap;
    if (!colored && !grey_flash && setup != (fnPlmSetup_Door_Blue & 0xFFFF))
      continue;
    if (!(dp & 0x8000) || dp == addr_kDefaultPlmDrawInstruction)  // custom (RAM) draw instruction, or nothing drawn yet
      continue;
    const unaligned_uint16 *p = (const unaligned_uint16 *)RomPtr_84orRAM(dp);
    const int blk = plm_block_indices[i] >> 1, bx = blk % w, by = blk / w;
    int x0 = bx, y0 = by, x1 = bx + 1, y1 = by + 1, gx = bx, gy = by;
    for (int seg = 0; seg < 8; seg++) {
      const uint16 v = *p++;
      const int cnt = (uint8)v;
      if (cnt == 0)
        break;
      p += cnt;
      const int ex = (v & 0x8000) ? gx + 1 : gx + cnt, ey = (v & 0x8000) ? gy + cnt : gy + 1;
      x0 = gx < x0 ? gx : x0;
      y0 = gy < y0 ? gy : y0;
      x1 = ex > x1 ? ex : x1;
      y1 = ey > y1 ? ey : y1;
      const uint16 off = *p;
      if (!off)
        break;
      gx = bx + (int8)off;
      gy = by + (int8)(off >> 8);
      p++;
    }
    // $84:C88A..C89C are the four red doors; green and yellow are the other coloured ones
    classes[n] = !colored || blue_cap ? PSP_GLOW_DOOR_BLUE : hdr >= 0xC88A && hdr <= 0xC89C ? PSP_GLOW_DOOR_RED : PSP_GLOW_DOOR_LIGHT;
    out[n++] = (PspGlowBox){(int16_t)(x0 * 16 - cx), (int16_t)(y0 * 16 - cy), (int16_t)(x1 * 16 - cx), (int16_t)(y1 * 16 - cy)};
  }
  const int bx0 = cx >> 4, bx1 = (cx + 255) >> 4, by0 = cy >> 4, by1 = (cy + 223) >> 4;
  for (int by = by0; by <= by1 && by < h && n < max; by++) {
    for (int bx = bx0; bx <= bx1 && bx < w && n < max; bx++) {
      const int idx = by * w + bx;
      if ((level_data[idx] >> 12) != 0xC)
        continue;
      const uint8 bts = BTS[idx];
      if (bts < 0x40 || bts > 0x43)
        continue;
      int ex = bx + 1, ey = by + 1;
      if (bts & 2) {
        while (ex - bx < 4 && ex < w && (level_data[by * w + ex] >> 12) == 0x5)
          ex++;
      } else {
        while (ey - by < 4 && ey < h && (level_data[ey * w + bx] >> 12) == 0xD)
          ey++;
      }
      classes[n] = PSP_GLOW_DOOR_BLUE;
      out[n++] = (PspGlowBox){(int16_t)(bx * 16 - cx), (int16_t)(by * 16 - cy), (int16_t)(ex * 16 - cx), (int16_t)(ey * 16 - cy)};
    }
  }
  return n;
}

// The whitelist (src/psp/psp_glow_list.h): PLMs by setup routine (their drawn blocks, the same walk as the doors) and enemy species by
// init routine (their hit box). classes[i] is the entry's glow class (PSP_GLOW_*, psp_glow_classes.h).
// The whitelist's class for the gate triggers (psp_glow_list.h, GLOW_GATES), -1 if it has none.
static int PspGlow_GateTriggerMode(void) {
  int mode = -1;
#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m) mode = (m);
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(pal, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_EPROJ(id, cols, cls)
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
  return mode;
}

// A rectangle of the Mode 7 plane (plane pixels, x1 / y1 exclusive) as a box in picture pixels: the inverse of the PPU's mapping
// (ppu.c PpuDrawBackground_mode7: the 13-bit origin and scroll, the 8.8 matrix, texture position = start + A x + B y, C x + D y), from the
// registers the game has set ($78..$83 matrix and origin, $B1 / $B3 scroll). The box is the bounds of the rotated rectangle, 1 pixel wider.
static inline int PspGlow_FloorI(float v) {
  const int i = (int)v;
  return v < (float)i ? i - 1 : i;
}
static bool PspGlow_M7Screen(PspGlowBox *out, int px0, int py0, int px1, int py1) {
  const int A = (int16)reg_M7A, B = (int16)reg_M7B, C = (int16)reg_M7C, D = (int16)reg_M7D;
  const int xc = ((int16)(reg_M7X << 3)) >> 3, yc = ((int16)(reg_M7Y << 3)) >> 3;
  const int hs = ((int16)(reg_BG1HOFS << 3)) >> 3, vs = ((int16)(reg_BG1VOFS << 3)) >> 3;
  int ch = hs - xc, cv = vs - yc;
  ch = (ch & 0x2000) ? (ch | ~1023) : (ch & 1023);
  cv = (cv & 0x2000) ? (cv | ~1023) : (cv & 1023);
  const int X0 = ((A * ch) & ~63) + ((B * cv) & ~63) + (xc << 8);  // texture position (8.8) of picture pixel (0, 0)
  const int Y0 = ((C * ch) & ~63) + ((D * cv) & ~63) + (yc << 8);
  const float det = (float)A * (float)D - (float)B * (float)C;
  if (det > -256.0f && det < 256.0f)  // no inverse
    return false;
  // The 1024 pixel plane repeats and the picture shows less than 512 pixels of it around its centre (128, 112): the rectangle's first corner is
  // taken to the repeat nearest that centre and the other corners keep their distance from it. (Wrapping every corner on its own splits a rectangle
  // that crosses the wrap point into two copies about 1000 pixels apart: a box over the whole picture, flashing as the scroll or the rotation passes.)
  const int XC = X0 + A * 128 + B * 112, YC = Y0 + C * 128 + D * 112;  // the texture position of the picture's centre
  const int dX0 = (((px0 * 256 - XC) + 0x20000) & 0x3FFFF) - 0x20000, dY0 = (((py0 * 256 - YC) + 0x20000) & 0x3FFFF) - 0x20000;
  float fx0 = 1e9f, fy0 = 1e9f, fx1 = -1e9f, fy1 = -1e9f;
  for (int k = 0; k < 4; k++) {
    const int dX = dX0 + ((k & 1) ? (px1 - px0) * 256 : 0), dY = dY0 + ((k & 2) ? (py1 - py0) * 256 : 0);
    const float x = ((float)D * (float)dX - (float)B * (float)dY) / det + 128.0f;
    const float y = ((float)A * (float)dY - (float)C * (float)dX) / det + 112.0f;
    fx0 = x < fx0 ? x : fx0;
    fx1 = x > fx1 ? x : fx1;
    fy0 = y < fy0 ? y : fy0;
    fy1 = y > fy1 ? y : fy1;
  }
  const int x0 = PspGlow_FloorI(fx0) - 1, y0 = PspGlow_FloorI(fy0) - 1, x1 = PspGlow_FloorI(fx1) + 2, y1 = PspGlow_FloorI(fy1) + 2;
  if (x1 <= 0 || y1 <= 0 || x0 >= 256 || y0 >= 224)
    return false;
  *out = (PspGlowBox){(int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1};
  return true;
}

// The Mode 7 emitters (GLOW_M7_RECT_COLOURS): the plane rectangle and colour range of each, with the box of the picture it can be in.
int PspGlow_ListM7Masks(PspGlowM7Mask *out, int max) {
  int n = 0;
#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m)
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(pal, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_M7_RECT_COLOURS(room, rx0, ry0, rx1, ry1, clo, chi, m) \
  if (n < max && irq_enable_mode7 && room_ptr == (room) && ((m) != PSP_GLOW_CERES_DOOR_MELT || PspGlow_CeresDoorMeltOn()) && \
      PspGlow_M7Screen(&out[n].box, (rx0), (ry0), (rx1), (ry1))) { \
    out[n].px0 = (int16_t)(rx0); \
    out[n].py0 = (int16_t)(ry0); \
    out[n].px1 = (int16_t)(rx1); \
    out[n].py1 = (int16_t)(ry1); \
    out[n].lo = (uint8_t)(clo); \
    out[n].hi = (uint8_t)(chi); \
    out[n].cls = (uint8_t)(m); \
    n++; \
  }
#define GLOW_EPROJ(id, cols, cls)
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
  return n;
}

// The title screen's baby metroid tube light: the "title screen baby metroid tube light" palette FX object ($8D:E1A0, list $8D:C7FA) rewrites
// colour index $54 / 2 = $2A..$2D, a Mode 7 picture pixel being a CGRAM index. The title's palette ($8C:E1E9) loads exactly the list's first step
// there (0113 000F 175C 0299: dark orange, red, yellow, orange), next to a blue ramp in $20..$29 and the other displays' $2E / $2F: a lamp's ramp.
// What glows is every pixel of those indices in the plane, whatever tiles hold them: the game animates exactly those pixels. They are found as
// separate groups of tiles (PspRenderer_M7ColourGroups), so two lamps are two boxes and not one over everything between them, and a group is only
// taken if it uses at least two of the four indices (a lamp's ramp; a stray pixel or two of one index is not a light). A group whose box in the
// picture is larger than a mask's texture is split in halves along its longer side, recursively, into pieces that fit; the pieces and groups that
// do not fit the masks left are dropped (the log says how many). Nothing here needs the PPU mode: a mask only takes pixels of Mode 7 rows.
// The log (PSP_LOG) lists the groups (plane position, pixels, indices used) and the boxes, to compare with the picture.
enum { kTitleMinKinds = 2, kTitleMaxDepth = 4 };

static int PspGlow_TitleRect(PspGlowM7Mask *out, int n, int max, int x0, int y0, int x1, int y1, int depth, int *lost) {
  PspGlowBox bx;
  if (!PspGlow_M7Screen(&bx, x0, y0, x1, y1))  // not in the picture (or no matrix): nothing to show
    return n;
  if (bx.x1 - bx.x0 <= PSP_GLOW_M7_MASK_DIM && bx.y1 - bx.y0 <= PSP_GLOW_M7_MASK_DIM) {
    if (n >= max) {
      ++*lost;
      return n;
    }
    out[n].box = bx;
    out[n].px0 = (int16_t)x0;
    out[n].py0 = (int16_t)y0;
    out[n].px1 = (int16_t)x1;
    out[n].py1 = (int16_t)y1;
    out[n].lo = 0x2A;
    out[n].hi = 0x2D;
    out[n].cls = (uint8_t)PSP_GLOW_CERES_BEACON;
    return n + 1;
  }
  const bool wide = x1 - x0 >= y1 - y0;
  const int a = wide ? x0 : y0, mid = a + ((((wide ? x1 : y1) - a) / 2) & ~7);
  if (depth >= kTitleMaxDepth || mid <= a) {
    ++*lost;
    return n;
  }
  n = PspGlow_TitleRect(out, n, max, x0, y0, wide ? mid : x1, wide ? y1 : mid, depth + 1, lost);
  return PspGlow_TitleRect(out, n, max, wide ? mid : x0, wide ? y0 : mid, x1, y1, depth + 1, lost);
}

int PspGlow_ListTitleM7Masks(PspGlowM7Mask *out, int max) {
  bool fx = false;
  for (int i = 0; i < 8; i++)
    fx |= palettefx_ids[i] == 0xE1A0;
  int n = 0, why = 1, lost = 0, ng = 0;
  PspM7Group g[8];
  if (max >= 1 && fx) {
    why = 2;
    ng = PspRenderer_M7ColourGroups(0x2A, 0x2D, g, 8);
    for (int i = 0; i < ng; i++) {
      if (g[i].kinds < kTitleMinKinds)
        continue;
      why = 3;
      n = PspGlow_TitleRect(out, n, max, g[i].x0, g[i].y0, g[i].x1, g[i].y1, 0, &lost);
    }
    if (n)
      why = 0;
  }
#if SM_PSP_LOG
  {
    static int last = -1;
    static unsigned nlog;
    const int key = why * 100 + n * 10 + (lost > 9 ? 9 : lost);
    if (key != last && nlog < 16) {  // why: 1 the palette FX object is not alive, 2 no group of 2+ indices in the plane, 3 groups but no box in the picture / left
      nlog++;
      PspLog("glow: title tube why=%d groups=%d masks=%d lost=%d m7=%04x,%04x,%04x,%04x x=%04x,%04x h=%04x,%04x bg=%02x gs=%u", why, ng, n, lost,
             (unsigned)reg_M7A, (unsigned)reg_M7B, (unsigned)reg_M7C, (unsigned)reg_M7D, (unsigned)reg_M7X, (unsigned)reg_M7Y, (unsigned)reg_BG1HOFS,
             (unsigned)reg_BG1VOFS, (unsigned)reg_BGMODE, (unsigned)game_state);
      for (int i = 0; i < n; i++)
        PspLog("glow: title tube mask %d plane x=%d..%d y=%d..%d picture x=%d..%d y=%d..%d", i, out[i].px0, out[i].px1, out[i].py0, out[i].py1,
               out[i].box.x0, out[i].box.x1, out[i].box.y0, out[i].box.y1);
    }
    last = key;
  }
#endif
  return n;
}

// The intro gunship engine flicker: palette FX $8D:E1A8 animates BG colour
// index $5F between white and black. Both the Ceres approach and the
// flight-to-Zebes scene use this same palette FX object.
//
// One mask for all engine groups: the union of their boxes in the picture, clamped to the picture (256 x 224), and of their plane rectangles.
// Where the ship is magnified (the Zebes flight starts at zoom $10, the Ceres approach just under $20) a group's box is far larger than the
// picture; splitting the plane rectangle into pieces of at most 128 picture pixels ran out of masks (or of splitting depth) and the engines had no
// glow until the ship was small again. The renderer samples a box larger than one mask texture every second pixel (GlowMaskStep).
int PspGlow_ListGunshipM7Masks(PspGlowM7Mask *out, int max) {
  bool fx = false;
  for (int i = 0; i < 8; i++)
    fx |= palettefx_ids[i] == 0xE1A8;

  const bool active = reg_BGMODE == 7 && fx;
  static bool was_active;
  if (active != was_active) {
    PspRenderer_InvalidateM7ColourGroups();
    was_active = active;
  }

  if (!active || max <= 0)
    return 0;

  PspM7Group g[8];
  const int ng = PspRenderer_M7ColourGroups(0x5F, 0x5F, g, 8);
  int sx0 = 256, sy0 = 224, sx1 = 0, sy1 = 0;     // the union in the picture
  int px0 = 0x7FFF, py0 = 0x7FFF, px1 = 0, py1 = 0;  // and in the plane
  for (int i = 0; i < ng; i++) {
    PspGlowBox bx;
    if (!PspGlow_M7Screen(&bx, g[i].x0, g[i].y0, g[i].x1, g[i].y1))
      continue;
    bx.x0 = bx.x0 < 0 ? 0 : bx.x0;
    bx.y0 = bx.y0 < 0 ? 0 : bx.y0;
    bx.x1 = bx.x1 > 256 ? 256 : bx.x1;
    bx.y1 = bx.y1 > 224 ? 224 : bx.y1;
    if (bx.x1 <= bx.x0 || bx.y1 <= bx.y0)
      continue;
    sx0 = bx.x0 < sx0 ? bx.x0 : sx0;
    sy0 = bx.y0 < sy0 ? bx.y0 : sy0;
    sx1 = bx.x1 > sx1 ? bx.x1 : sx1;
    sy1 = bx.y1 > sy1 ? bx.y1 : sy1;
    px0 = g[i].x0 < px0 ? g[i].x0 : px0;
    py0 = g[i].y0 < py0 ? g[i].y0 : py0;
    px1 = g[i].x1 > px1 ? g[i].x1 : px1;
    py1 = g[i].y1 > py1 ? g[i].y1 : py1;
  }
  if (sx1 <= sx0 || sy1 <= sy0)
    return 0;
  out[0].box = (PspGlowBox){(int16_t)sx0, (int16_t)sy0, (int16_t)sx1, (int16_t)sy1};
  out[0].px0 = (int16_t)px0;
  out[0].py0 = (int16_t)py0;
  out[0].px1 = (int16_t)px1;
  out[0].py1 = (int16_t)py1;
  out[0].lo = 0x5F;
  out[0].hi = 0x5F;
  out[0].cls = (uint8_t)PSP_GLOW_GUNSHIP_ENGINE;
  return 1;
}

int PspGlow_ListBoxes(PspGlowBox *out, uint8_t *classes, int max) {
  const int w = room_width_in_blocks, h = room_height_in_blocks, cx = layer1_x_pos, cy = layer1_y_pos;
  int n = 0;
  if (w <= 0 || w > 0x100 || h <= 0 || h > 0x100)
    return 0;
  for (int i = 0; i < 40 && n < max; i++) {
    const uint16 hdr = plm_header_ptr[i];
    if (!(hdr & 0x8000))
      continue;
    const uint16 setup = GET_WORD(RomPtr_84(hdr)), ilist = GET_WORD(RomPtr_84(hdr) + 2);
    int mode = -1;
#define GLOW_PLM(fn, m) if (setup == (uint16)((fn) & 0xFFFF)) mode = (m); else
#define GLOW_PLM_LIST(il, m) if (ilist == (uint16)(il)) mode = (m); else
#define GLOW_PLM_DRAW(fn, draw, m) if (setup == (uint16)((fn) & 0xFFFF) && plm_instruction_draw_ptr[i] == (uint16)(draw)) mode = (m); else
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m)
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(pal, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_EPROJ(id, cols, cls)
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
    {}
    if (mode < 0)
      continue;
    const uint16 dp = plm_instruction_draw_ptr[i];
    // $84:8DA0, the default draw instruction, is invalid (count 80h) and never drawn: a PLM that has not drawn yet (a hidden item
    // in a shot block, sleeping in $84:E007) holds it, and walking it made a box over most of the room.
    if (!(dp & 0x8000) || dp == addr_kDefaultPlmDrawInstruction)
      continue;
    const unaligned_uint16 *p = (const unaligned_uint16 *)RomPtr_84orRAM(dp);
    const int blk = plm_block_indices[i] >> 1, bx = blk % w, by = blk / w;
    int x0 = bx, y0 = by, x1 = bx + 1, y1 = by + 1, gx = bx, gy = by;
    for (int seg = 0; seg < 8; seg++) {
      const uint16 v = *p++;
      const int cnt = (uint8)v;
      if (cnt == 0)
        break;
      p += cnt;
      const int ex = (v & 0x8000) ? gx + 1 : gx + cnt, ey = (v & 0x8000) ? gy + cnt : gy + 1;
      x0 = gx < x0 ? gx : x0;
      y0 = gy < y0 ? gy : y0;
      x1 = ex > x1 ? ex : x1;
      y1 = ey > y1 ? ey : y1;
      const uint16 off = *p;
      if (!off)
        break;
      gx = bx + (int8)off;
      gy = by + (int8)(off >> 8);
      p++;
    }
    out[n] = (PspGlowBox){(int16_t)(x0 * 16 - cx), (int16_t)(y0 * 16 - cy), (int16_t)(x1 * 16 - cx), (int16_t)(y1 * 16 - cy)};
    classes[n++] = (uint8_t)mode;
  }
  const int gate_mode = PspGlow_GateTriggerMode();
  if (gate_mode >= 0) {  // gate triggers: shootable level blocks (type 0xC) with BTS 0x46..0x4D (left/right blue, red, green, yellow): the switch's lamp
    const int bx0 = cx >> 4, bx1 = (cx + 255) >> 4, by0 = cy >> 4, by1 = (cy + 223) >> 4;
    for (int by = by0; by <= by1 && by < h && n < max; by++) {
      for (int bx = bx0; bx <= bx1 && bx < w && n < max; bx++) {
        const int idx = by * w + bx;
        if ((level_data[idx] >> 12) != 0xC)
          continue;
        const uint8 bts = BTS[idx];
        if (bts < 0x46 || bts > 0x4D)
          continue;
        out[n] = (PspGlowBox){(int16_t)(bx * 16 - cx), (int16_t)(by * 16 - cy), (int16_t)(bx * 16 + 16 - cx), (int16_t)(by * 16 + 16 - cy)};
        classes[n++] = (uint8_t)gate_mode;
      }
    }
  }
  {  // Mode 7 rooms (Ceres Station's rotating elevator shaft): plane rectangles and colours, as boxes of the picture
#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m)
#define GLOW_SPRITE(pal, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_M7_RECT(room, px0, py0, px1, py1, m) \
  if (n < max && irq_enable_mode7 && room_ptr == (room) && PspGlow_M7Screen(&out[n], (px0), (py0), (px1), (py1))) \
    classes[n++] = (uint8_t)(m);
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m) \
  if (n < max && irq_enable_mode7 && room_ptr == (room)) { \
    int r[4]; \
    if (PspRenderer_M7ColourRect((lo), (hi), &r[0], &r[1], &r[2], &r[3]) && PspGlow_M7Screen(&out[n], r[0], r[1], r[2], r[3])) \
      classes[n++] = (uint8_t)(m); \
  }
#define GLOW_EPROJ(id, cols, cls)
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
  }
  const int ne = num_enemies_in_room < 32 ? num_enemies_in_room : 32;
  for (int i = 0; i < ne && n < max; i++) {
    const EnemyData *e = &enemy_data[i];
    if (!(e->enemy_ptr & 0x8000) || (e->properties & (kEnemyProps_Deleted | kEnemyProps_Invisible)))  // a destroyed or hidden one has no lights
      continue;
    const EnemyDef *ed = get_EnemyDef_A2(e->enemy_ptr);
    const uint32 init = (uint32)ed->bank << 16 | ed->ai_init;  // the full address: another bank's routine may share the low 16 bits
    int mode = -1;
    (void)init;  // unused while psp_glow_list.h has no GLOW_ENEMY entry
#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m) if (init == (uint32)(fn)) mode = (m); else
#define GLOW_GATES(m)
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(pal, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_EPROJ(id, cols, cls)
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
    {}
    if (mode < 0)
      continue;
    const int px = (int)e->x_pos - cx, py = (int)e->y_pos - cy, rx = e->x_width, ry = e->y_height;
    out[n] = (PspGlowBox){(int16_t)(px - rx), (int16_t)(py - ry), (int16_t)(px + rx), (int16_t)(py + ry)};
    classes[n++] = (uint8_t)mode;
  }
  return n;
}

// The sprite whitelist (psp_glow_list.h): GLOW_SPRITE rules as written, and for each enemy of a GLOW_ENEMY_SPRITE species a rule made of
// the enemy's own OBJ palette (palette_index bits 9..11) and its first tile (vram_tiles_index) and the next span - 1 tiles: the enemy's
// sprites are drawn with chr = palette_index | vram_tiles_index | the spritemap's tile (DrawSpritemap).
// Whether an enemy of the species with this init routine (full address) is in the room, not destroyed.
static bool PspGlow_EnemyInRoom(uint32 init) {
  const int ne = num_enemies_in_room < 32 ? num_enemies_in_room : 32;
  for (int i = 0; i < ne; i++) {
    const EnemyData *e = &enemy_data[i];
    if (!(e->enemy_ptr & 0x8000) || (e->properties & kEnemyProps_Deleted))
      continue;
    const EnemyDef *ed = get_EnemyDef_A2(e->enemy_ptr);
    if (((uint32)ed->bank << 16 | ed->ai_init) == init)
      return true;
  }
  return false;
}

// The power bomb HDMA objects ($88:8AA4 / $88:A2A6) are up with no power bomb placed ($0CEE = 0): the crystal flash (88:IsCrystalFlashActive). The Ceres
// Station's last explosion also spawns the power bomb's objects, but it is not in gameplay, where the renderer asks.
bool PspGlow_CrystalFlashOn(void) {
  static bool active;
  if (!(power_bomb_explosion_status & 0x8000))
    active = false;
  else if (power_bomb_flag == 0)
    active = true;
  return active;
}

// The power bomb is in its after-glow ($88:8B98) and the fixed colour has faded to black. The after-glow steps once a frame (only the low byte of
// its timer is reloaded, so it stays negative): from (18,13,13 of 31) it is black on frame 18, the clean-up ($88:8B4E) follows on frame 32.
bool PspGlow_BlastLightDone(void) {
  if (!(power_bomb_explosion_status & 0x8000) || ((reg_COLDATA[0] | reg_COLDATA[1] | reg_COLDATA[2]) & 0x1F))
    return false;
  for (int i = 0; i < 6; i++)
    if (hdma_object_channels_bitmask[i] && (uint8)hdma_object_pre_instruction_bank[i] == 0x88 &&
        hdma_object_pre_instructions[i] == FUNC16(HdmaobjPreInstr_PowerBombExplode_Stage5_Afterglow))
      return true;
  return false;
}

// The power bomb / crystal flash routine is running; the renderer holds all other glow back for its length (psp_renderer.c, GlowCollect).
// Power bomb: its HDMA objects from the spawn ($88:8AA4: status $0592 bit 15, power bomb flag $0CEE set at placement $90:C036) through the explosion and
// the after-glow ($88:8B98), until its light has faded out (PspGlow_BlastLightDone). Crystal flash: if Samus is at the explosion, $90:D5A2 starts it in that
// same call (Samus movement handler $90:D678, raise), then $90:D6CE (ammo) until the ring around Samus goes ($90:D75B, finish). The crystal flash's HDMA flash and
// after-glow ($88:A552, $88:A35D) are over long before the ammo is, so the handler, not the status bit, ends the hold. (The original's after-glow
// never ends in backdrop colour rooms; here those colour writers skip a crystal flash, sm_88.c IsCrystalFlashActive.)
bool PspGlow_BlastRoutineOn(void) {
  if ((power_bomb_explosion_status & 0x8000) && power_bomb_flag != 0)
    return !PspGlow_BlastLightDone();
  const uint16 h = samus_movement_handler;
  return h == FUNC16(SamusMoveHandler_CrystalFlashStart) || h == FUNC16(SamusMoveHandler_CrystalFlashMain);
}

// A "Samus loading" palette FX object ($8D:E1F4 / E1F8 / E1FC: power / varia / gravity suit) is alive: Samus is coming back from a save.
static bool PspGlow_SamusLoading(void) {
  for (int i = 0; i < 8; i++) {
    const uint16 id = palettefx_ids[i];
    if (id == 0xE1F4 || id == 0xE1F8 || id == 0xE1FC)
      return true;
  }
  return false;
}

// A palette FX object with this ID ($8D:F745 table: the object's ID, what palettefx_ids holds) is alive (Torizo belly: $F759 Bomb, $F75D Golden).
static bool PspGlow_PaletteFxAlive(uint16 id) {
  for (int i = 0; i < 8; i++)
    if (palettefx_ids[i] == id)
      return true;
  return false;
}

// An enemy's own rule, unless an identical one is there already: the enemies of one species in a room (a room of Space Pirates) share their tiles, so
// they give one rule, not one each (a rule that repeats an earlier one never matches: the first match wins).
static void PspGlow_AddEnemyRule(PspGlowSprRule *out, int *n, int max, PspGlowSprRule r) {
  for (int j = 0; j < *n; j++)
    if (out[j].tile_lo == r.tile_lo && out[j].tile_hi == r.tile_hi && out[j].mask == r.mask && out[j].pal == r.pal && out[j].cls == r.cls)
      return;
  if (*n < max)
    out[(*n)++] = r;
}

// The whitelist's enemy projectiles (GLOW_EPROJ), by their bank $86 definition: what the sprites they draw glow with.
bool PspGlow_EprojRule(uint16_t id, uint16_t *cols, uint8_t *cls) {
#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m)
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(pal, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_EPROJ(eid, c, k) if (id == (uint16_t)(eid)) { *cols = (uint16_t)(c); *cls = (uint8_t)(k); return true; }
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
  return false;
}

// The whitelist's enemy OAM sources: select an individual enemy instance
// by enemy ID and parameter_1 before tagging the OAM it has just drawn.
bool PspGlow_EnemyOamRule(uint16_t id, uint16_t parameter_1,
                          uint16_t *cols, uint8_t *cls) {
#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m)
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(p, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_EPROJ(eid, c, k)
#define GLOW_ENEMY_OAM(eid, pmask, pvalue, c, k) \
  if (id == (uint16_t)(eid) && \
      (parameter_1 & (uint16_t)(pmask)) == (uint16_t)(pvalue)) { \
    *cols = (uint16_t)(c); \
    *cls = (uint8_t)(k); \
    return true; \
  }
#include "src/psp/psp_glow_list.h"
#undef GLOW_ENEMY_OAM
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
  return false;
}

int PspGlow_SpriteRules(PspGlowSprRule *out, int max) {
  int n = 0;
  /* A frozen enemy is drawn with OBJ palette 6 ($A0 WriteEnemyOams: palette_index 3072), the beam's: a rule without colours for each, first
   * (the first rule that matches wins), over the tiles of its graphics (the spritemaps' tiles are in name table 1: 0x100 + vram_tiles_index
   * + the tile), so the beam rule below does not take it, and the beam's own tiles (name table 0) are out of its reach. */
  {
    const int nf = num_enemies_in_room < 32 ? num_enemies_in_room : 32;
    int nx = 0;
    for (int i = 0; i < nf && nx < 6 && n < max; i++) {
      const EnemyData *e = &enemy_data[i];
      if (!(e->enemy_ptr & 0x8000) || (e->properties & kEnemyProps_Deleted) || !e->frozen_timer)
        continue;
      const unsigned cnt = get_EnemyDef_A2(e->enemy_ptr)->tile_data_size >> 5;
      const uint16 lo = (uint16)((0x100u + (e->vram_tiles_index & 0xFFu)) & 0x1FFu);
      const uint16 hi = (uint16)(lo + cnt - 1 > 0x1FFu ? 0x1FFu : lo + cnt - 1);
      bool dup = false;
      for (int j = 0; j < n; j++)
        dup |= out[j].mask == 0 && out[j].tile_lo == lo && out[j].tile_hi == hi;
      if (cnt == 0 || dup)
        continue;
      out[n++] = (PspGlowSprRule){lo, hi, 0, 6, 0};
      nx++;
    }
  }

  /* Work robot ($A8:E8FF, tiles $B1:D000, 96 tiles; OBJ palette 1 or 3 per room's enemy set, never 6). Rules are first-match and palette-independent (8), and they
   * come before the whitelist, so no other rule (the spark trail's absolute tiles, the beam palette) can take the robot's own sprites.
   * Eye = the pixels of colours 9..C (the palette animation $A8:CC67 pulses them), glowing as Ridley's and the pirates' eyes do (PSP_GLOW_SPR_EYE); a
   * deactivated robot (animation timer 0) has them fixed dark, so no glow. Everything else of the robot: no glow. */
  {
    const int ne = num_enemies_in_room < 32 ? num_enemies_in_room : 32;
    for (int i = 0; i < ne && n < max; i++) {
      const EnemyData *e = &enemy_data[i];
      if (!(e->enemy_ptr & 0x8000) || (e->properties & kEnemyProps_Deleted))
        continue;
      const EnemyDef *ed = get_EnemyDef_A2(e->enemy_ptr);
      const uint32 init = (uint32)ed->bank << 16 | ed->ai_init;
      if (init != (uint32)fnWreckedShipRobot_Init && init != (uint32)fnWreckedShipRobotDeactivated_Init)
        continue;
      const uint16 base = (uint16)((0x100u + (e->vram_tiles_index & 0xFFu)) & 0x1FFu);
      const unsigned cnt = ed->tile_data_size >> 5;
      const uint16 hi = (uint16)(base + (cnt ? cnt : 0x60u) - 1u > 0x1FFu ? 0x1FFu : base + (cnt ? cnt : 0x60u) - 1u);
      /* The eye is a few pixels of colours 9..C in each of three head poses, inside a larger sprite whose FIRST tile is not the eye's (a rule on one first
       * tile missed it). One rule over all the robot's tiles, colours 9..C only: the robot's other tiles have none of them, so only the eye glows. A
       * deactivated robot has the eye fixed dark: a rule without colours (it also keeps the other rules off the robot's sprites). */
      const uint16 eye = wrecked_ship_robot_palanim_timer != 0 ? (uint16)((1u << 9) | (1u << 10) | (1u << 11) | (1u << 12)) : (uint16)0;
      PspGlow_AddEnemyRule(out, &n, max, (PspGlowSprRule){base, hi, eye, 8, eye ? (uint8_t)PSP_GLOW_SPR_EYE : (uint8_t)0});
    }
  }

// Crystal Flash's Samus spritemap uses palette 6, tiles 000h..00Eh (the OAM records observed during the Crystal Flash pose). Keep its white pixels out of the general beam glow: SPR_CRYSTAL emits only saturated colours. This follows the frozen-enemy exclusions and precedes the broad palette-6 SPR_BEAM whitelist rule; projectile-tagged enemy sprites are matched first by the renderer and are unaffected.
  if (PspGlow_CrystalFlashOn() && n < max)
    out[n++] = (PspGlowSprRule){0x000, 0x00E, 0xFFFEu, 6, PSP_GLOW_SPR_CRYSTAL};

#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m)
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(pal, lo, hi, cols, cls) if (n < max) out[n++] = (PspGlowSprRule){(uint16_t)(lo), (uint16_t)(hi), (uint16_t)(cols), (uint8_t)(pal), (uint8_t)(PspGlow_CrystalFlashOn() && (pal) == 5 && (lo) == 0x026 && (hi) == 0x027 ? PSP_GLOW_SPR_CRYSTAL : (cls))};
#define GLOW_SAMUS_SPECIAL(cols, cls) if (n < max && PspRenderer_SamusSpecialActive()) out[n++] = (PspGlowSprRule){0, 0x1FF, (uint16_t)(cols), 4, (uint8_t)(PspGlow_CrystalFlashOn() || samus_movement_handler == FUNC16(kSamusMoveHandler_CrystalFlashFinish) ? PSP_GLOW_SPR_CRYSTAL : (cls))};
#define GLOW_SAMUS_LOADING(cols, cls) if (n < max && PspGlow_SamusLoading()) out[n++] = (PspGlowSprRule){0, 0x1FF, (uint16_t)(cols), 4, (uint8_t)(cls)};
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls)
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls) if (n < max && PspGlow_EnemyInRoom((uint32)(fn))) out[n++] = (PspGlowSprRule){(uint16_t)(lo), (uint16_t)(hi), (uint16_t)(cols), (uint8_t)(pal), (uint8_t)(cls)};
#define GLOW_EPROJ(id, cols, cls)
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
  const int ne = num_enemies_in_room < 32 ? num_enemies_in_room : 32;
  for (int i = 0; i < ne && n < max; i++) {
    const EnemyData *e = &enemy_data[i];
    if (!(e->enemy_ptr & 0x8000) || (e->properties & kEnemyProps_Deleted))
      continue;
    const EnemyDef *ed = get_EnemyDef_A2(e->enemy_ptr);
    const uint32 init = (uint32)ed->bank << 16 | ed->ai_init;
    const uint16 base = (uint16)((0x100u + (e->vram_tiles_index & 0xFFu)) & 0x1FFu);  /* name table 1: the spritemaps' tiles all have bit 8 */
    (void)init, (void)base;
#define GLOW_PLM(fn, m)
#define GLOW_PLM_LIST(il, m)
#define GLOW_PLM_DRAW(fn, draw, m)
#define GLOW_ENEMY(fn, m)
#define GLOW_GATES(m)
#define GLOW_M7_RECT(room, x0, y0, x1, y1, m)
#define GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, lo, hi, m)
#define GLOW_M7_COLOURS(room, lo, hi, m)
#define GLOW_SPRITE(p, lo, hi, cols, cls)
#define GLOW_SAMUS_SPECIAL(cols, cls)
#define GLOW_SAMUS_LOADING(cols, cls)
/* span 0: all of the enemy's own tiles (its definition's tile data size / 32) */
#define GLOW_ENEMY_RULE_PAL_(pal, span, cols, cls) \
  { \
    const unsigned span_ = (span) ? (unsigned)(span) : (unsigned)(ed->tile_data_size >> 5); \
    if (span_) \
      PspGlow_AddEnemyRule(out, &n, max, (PspGlowSprRule){base, (uint16_t)(base + span_ - 1u > 0x1FFu ? 0x1FFu : base + span_ - 1u), (uint16_t)(cols), (uint8_t)(pal), (uint8_t)(cls)});  /* pal 8: any palette (the tiles are the enemy's own, and its spritemaps pick the palette) */ \
  }
#define GLOW_ENEMY_RULE_(span, cols, cls) GLOW_ENEMY_RULE_PAL_(8, span, cols, cls)
#define GLOW_ENEMY_SPRITE(fn, span, cols, cls) \
  if (init == (uint32)(fn) && \
      (init != (uint32)fnBeetom_Init || \
       e->ai_var_C == (uint16)fnBeetom_Func_32 || \
       e->ai_var_C == (uint16)fnBeetom_Func_33) && \
      ((uint32)(fn) != (uint32)fnBlueBrinstarFaceBlock_Init || (collected_items & 0x0004u))) \
    GLOW_ENEMY_RULE_(span, cols, cls)
/* One species by its enemy ID ($A0 header address) where several share an init routine (mellow / mella / memu) */
#define GLOW_ENEMY_ID_SPRITE(id, span, cols, cls) \
  if (e->enemy_ptr == (id)) \
    GLOW_ENEMY_RULE_(span, cols, cls)
/* The same for one OBJ palette only, and only while the palette FX object `fx` is alive (the Torizos' eyes and belly) */
#define GLOW_ENEMY_ID_PAL_FX_SPRITE(id, pal, fx, span, cols, cls) \
  if (e->enemy_ptr == (id) && PspGlow_PaletteFxAlive(fx)) \
    GLOW_ENEMY_RULE_PAL_(pal, span, cols, cls)
#define GLOW_ENEMY_SPRITE_TILES(fn, pmask, pvalue, lo, hi, cols, cls) \
  if (init == (uint32)(fn) && (e->parameter_1 & (uint16)(pmask)) == (uint16)(pvalue)) { \
    const unsigned tile_lo_ = (unsigned)(lo); \
    const unsigned tile_hi_ = (unsigned)(hi); \
    const unsigned tile_count_ = (unsigned)(ed->tile_data_size >> 5); \
    const unsigned rule_lo_ = (unsigned)base + tile_lo_; \
    const unsigned rule_hi_ = (unsigned)base + tile_hi_; \
    if (tile_hi_ >= tile_lo_ && tile_hi_ < tile_count_ && rule_lo_ <= 0x1FFu) \
      PspGlow_AddEnemyRule(out, &n, max, (PspGlowSprRule){(uint16_t)rule_lo_, \
          (uint16_t)(rule_hi_ > 0x1FFu ? 0x1FFu : rule_hi_), (uint16_t)(cols), 8, (uint8_t)(cls)}); \
  }
#define GLOW_SPRITE_IF(fn, pal, lo, hi, cols, cls)
#define GLOW_EPROJ(id, cols, cls)
#include "src/psp/psp_glow_list.h"
#undef GLOW_EPROJ
#undef GLOW_SPRITE_IF
#undef GLOW_PLM
#undef GLOW_PLM_LIST
#undef GLOW_PLM_DRAW
#undef GLOW_ENEMY
#undef GLOW_GATES
#undef GLOW_M7_RECT
#undef GLOW_M7_RECT_COLOURS
#undef GLOW_M7_COLOURS
#undef GLOW_SPRITE
#undef GLOW_SAMUS_SPECIAL
#undef GLOW_SAMUS_LOADING
#undef GLOW_ENEMY_SPRITE
#undef GLOW_ENEMY_ID_SPRITE
#undef GLOW_ENEMY_ID_PAL_FX_SPRITE
#undef GLOW_ENEMY_SPRITE_TILES
#undef GLOW_ENEMY_RULE_
#undef GLOW_ENEMY_RULE_PAL_
  }
#if SM_PSP_LOG
  {  /* what the room holds and which rules came of it, once per room (a species that should glow and has no rule line here is the cause) */
    static uint16 last_room = 0xFFFF;
    static unsigned nlog;
    if (room_ptr != last_room && nlog < 40) {
      last_room = room_ptr;
      nlog++;
      PspLog("glow: rules room=%04x enemies=%d rules=%d/%d morph=%d", (unsigned)room_ptr, (int)num_enemies_in_room, n, max, (int)((collected_items >> 2) & 1));
      const int nl = num_enemies_in_room < 16 ? num_enemies_in_room : 16;
      for (int i = 0; i < nl; i++) {
        const EnemyData *e = &enemy_data[i];
        if (!(e->enemy_ptr & 0x8000) || (e->properties & kEnemyProps_Deleted))
          continue;
        const EnemyDef *ed = get_EnemyDef_A2(e->enemy_ptr);
        PspLog("glow: rules enemy %d init=%06x ptr=%04x tiles=%03x+%02x pal=%04x", i, (unsigned)((uint32)ed->bank << 16 | ed->ai_init), (unsigned)e->enemy_ptr,
               (unsigned)(0x100u + (e->vram_tiles_index & 0xFFu)), (unsigned)(ed->tile_data_size >> 5), (unsigned)e->palette_index);
      }
      for (int i = 0; i < n && i < 24; i++)
        PspLog("glow: rules %d tiles=%03x..%03x cols=%04x pal=%d cls=%d", i, (unsigned)out[i].tile_lo, (unsigned)out[i].tile_hi, (unsigned)out[i].mask, (int)out[i].pal, (int)out[i].cls);
    }
  }
#endif
  return n;
}
#endif

void ProcessPlmDrawInstruction(uint16 v0) {  // 0x84861E
  int v1 = v0 >> 1;
  unaligned_uint16 *p = (unaligned_uint16 *)RomPtr_84orRAM(plm_instruction_draw_ptr[v1]);
  uint16 dst = plm_block_indices[v1], dst_base = dst;
  while (1) {
    uint16 v4 = *p++;
    if (v4 & 0x8000) {
      for (int i = 0, t = room_width_in_blocks * 2; i < (uint8)v4; i++)
        level_data[(dst + i * t) >> 1] = *p++;
    } else {
      for (int i = 0; i < (uint8)v4; i++)
        level_data[(dst + i * 2) >> 1] = *p++;
    }
    if (!*p)
      break;
    dst = dst_base + 2 * ((int8)*p + (int8)(*p >> 8) * room_width_in_blocks);
    p++;
  }
}

const uint8 *PlmInstr_Sleep(const uint8 *plmp, uint16 k) {  // 0x8486B4
  plm_instr_list_ptrs[k >> 1] = plmp - RomBankBase(0x84) - 2;
  return 0;
}

const uint8 *PlmInstr_Delete(const uint8 *plmp, uint16 k) {  // 0x8486BC
  plm_header_ptr[k >> 1] = 0;
  return 0;
}

const uint8 *PlmInstr_PreInstr(const uint8 *plmp, uint16 k) {  // 0x8486C1
  plm_pre_instrs[k >> 1] = GET_WORD(plmp);
  return plmp + 2;
}

const uint8 *PlmInstr_ClearPreInstr(const uint8 *plmp, uint16 k) {  // 0x8486CA
  plm_pre_instrs[k >> 1] = FUNC16(PlmPreInstr_Empty);
  return plmp;
}

void CallPlmInstrFunc(uint32 ea) {
  switch (ea) {
  case fnVariaSuitPickup: VariaSuitPickup(); return;
  case fnGravitySuitPickup: GravitySuitPickup(); return;
  default: Unreachable();
  }
}

const uint8 *PlmInstr_CallFunction(const uint8 *plmp, uint16 k) {  // 0x84870B
  CallPlmInstrFunc(Load24((LongPtr *)plmp));
  return plmp + 3;
}

const uint8 *PlmInstr_Goto(const uint8 *plmp, uint16 k) {  // 0x848724
  return INSTRB_RETURN_ADDR(GET_WORD(plmp));
}


const uint8 *PlmInstr_DecrementAndBranchNonzero(const uint8 *plmp, uint16 k) {  // 0x84873F
  if (plm_timers[k >> 1]-- == 1)
    return plmp + 2;
  else
    return PlmInstr_Goto(plmp, k);
}

const uint8 *PlmInstr_SetTimer(const uint8 *plmp, uint16 k) {  // 0x84874E
  *((uint8 *)plm_timers + k) = *plmp;
  return plmp + 1;
}

const uint8 *PlmInstr_LoadItemPlmGfx(const uint8 *plmp, uint16 k) {  // 0x848764
  uint16 v2 = plm_item_gfx_index;
  plm_variables[k >> 1] = plm_item_gfx_index;
  plm_item_gfx_index = (v2 + 2) & 6;
  int v3 = v2 >> 1;
  int r18 = kPlmVramAddresses[v3];
  int r20 = kPlmTileDataOffs[v3];
  int R22 = kPlmStartingTileNumber[v3];
  plm_item_gfx_ptrs[v3] = plmp - RomBankBase(0x84);
  int v4 = vram_write_queue_tail;
  VramWriteEntry *v5 = gVramWriteEntry(vram_write_queue_tail);
  v5->size = 256;
  v5->src.addr = GET_WORD(plmp);
  v5->src.bank = 0x89;
  v5->vram_dst = r18;
  vram_write_queue_tail = v4 + 7;
  plmp += 2;
  int v7 = r20;
  int R24 = r20 + 16;
  do {
    *(unaligned_uint16 *)((uint8 *)&tile_table.tables[0].top_left + v7) = R22 + (plmp[0] << 10);
    ++R22;
    plmp++;
    v7 += 2;
  } while (v7 != R24);
  return plmp;
}

const uint8 *PlmInstr_CopyFromRamToVram(const uint8 *plmp, uint16 k) {  // 0x8487E5
  uint16 v2 = vram_write_queue_tail;
  VramWriteEntry *v4 = gVramWriteEntry(vram_write_queue_tail);
  v4->size = GET_WORD(plmp);
  v4->src.addr = GET_WORD(plmp + 2);
  v4->src.bank = plmp[4];
  v4->vram_dst = GET_WORD(plmp + 5);
  vram_write_queue_tail = v2 + 7;
  return plmp + 7;
}

const uint8 *PlmInstr_GotoIfBossBitSet(const uint8 *plmp, uint16 k) {  // 0x84880E
  if (CheckBossBitForCurArea(plmp[0]))
    return PlmInstr_Goto(plmp + 1, k);
  else
    return plmp + 3;
}

const uint8 *PlmInstr_GotoIfEventSet(const uint8 *plmp, uint16 k) {  // 0x84882D
  if (CheckEventHappened(GET_WORD(plmp)))
    return PlmInstr_Goto(plmp + 2, k);
  else
    return plmp + 4;
}

const uint8 *PlmInstr_SetEvent(const uint8 *plmp, uint16 k) {  // 0x84883E
  SetEventHappened(GET_WORD(plmp));
  return plmp + 2;
}

const uint8 *PlmInstr_GotoIfChozoSet(const uint8 *plmp, uint16 k) {  // 0x848848
  uint16 v3 = plm_room_arguments[k >> 1];
  int idx = PrepareBitAccess(v3);
  if (!sign16(v3) && ((bitmask & room_chozo_bits[idx]) != 0))
    return PlmInstr_Goto(plmp, k);
  else
    return plmp + 2;
}

const uint8 *PlmInstr_SetRoomChozoBit(const uint8 *plmp, uint16 k) {  // 0x848865
  uint16 v3 = plm_room_arguments[k >> 1];
  if (!sign16(v3)) {
    int idx = PrepareBitAccess(v3);
    room_chozo_bits[idx] |= bitmask;
  }
  return plmp;
}

const uint8 *PlmInstr_GotoIfItemBitSet(const uint8 *plmp, uint16 k) {  // 0x84887C
  uint16 v2 = plm_room_arguments[k >> 1];
  int idx = PrepareBitAccess(v2);
  if (!sign16(v2) && (bitmask & item_bit_array[idx]) != 0)
    return PlmInstr_Goto(plmp, k);
  else
    return plmp + 2;
}

const uint8 *PlmInstr_SetItemBit(const uint8 *plmp, uint16 k) {  // 0x848899
  uint16 v2 = plm_room_arguments[k >> 1];
  if (!sign16(v2)) {
    uint16 v3 = PrepareBitAccess(v2);
    item_bit_array[v3] |= bitmask;
  }
  return plmp;
}

const uint8 *PlmInstr_PickupBeamAndShowMessage(const uint8 *plmp, uint16 k) {  // 0x8488B0
  uint16 t = GET_WORD(plmp);
  bool first = (collected_beams & t) == 0;
  collected_beams |= t;
  equipped_beams |= t;
  equipped_beams &= ~((t << 1) & 8);
  equipped_beams &= ~((t >> 1) & 4);
  UpdateBeamTilesAndPalette();
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(plmp[2]);
  return plmp + 3;
}

const uint8 *PlmInstr_PickupEquipmentAndShowMessage(const uint8 *plmp, uint16 k) {  // 0x8488F3
  uint16 t = GET_WORD(plmp);
  bool first = (collected_items & t) == 0;
  equipped_items |= t;
  collected_items |= t;
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(plmp[2]);
  return plmp + 3;
}

const uint8 *PlmInstr_PickupEquipmentAddGrappleShowMessage(const uint8 *plmp, uint16 k) {  // 0x84891A
  uint16 t = GET_WORD(plmp);
  bool first = (collected_items & t) == 0;
  equipped_items |= t;
  collected_items |= t;
  AddGrappleToHudTilemap();
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(5);
  return plmp + 2;
}

const uint8 *PlmInstr_PickupEquipmentAddXrayShowMessage(const uint8 *plmp, uint16 k) {  // 0x848941
  uint16 t = GET_WORD(plmp);
  bool first = (collected_items & t) == 0;
  equipped_items |= t;
  collected_items |= t;
  AddXrayToHudTilemap();
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(6);
  return plmp + 2;
}

const uint8 *PlmInstr_CollectHealthEnergyTank(const uint8 *plmp, uint16 k) {  // 0x848968
  bool first = samus_max_health < 100;
  samus_max_health += GET_WORD(plmp);
  samus_health = samus_max_health;
  samus_reserve_health = samus_max_reserve_health;
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(1);
  return plmp + 2;
}

const uint8 *PlmInstr_CollectHealthReserveTank(const uint8 *plmp, uint16 k) {  // 0x848986
  bool first = samus_max_reserve_health == 0;
  samus_max_reserve_health += GET_WORD(plmp);
  samus_reserve_health = samus_max_reserve_health;
  if (!reserve_health_mode)
    ++reserve_health_mode;
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(0x19);
  return plmp + 2;
}

const uint8 *PlmInstr_CollectAmmoMissileTank(const uint8 *plmp, uint16 k) {  // 0x8489A9
  uint16 t = GET_WORD(plmp);
  bool first = samus_max_missiles == 0;
  samus_max_missiles += t;
  samus_missiles += t;
  AddMissilesToHudTilemap();
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(2);
  return plmp + 2;
}

const uint8 *PlmInstr_CollectAmmoSuperMissileTank(const uint8 *plmp, uint16 k) {  // 0x8489D2
  uint16 t = GET_WORD(plmp);
  bool first = samus_max_super_missiles == 0;
  samus_max_super_missiles += t;
  samus_super_missiles += t;
  AddSuperMissilesToHudTilemap();
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(3);
  return plmp + 2;
}

const uint8 *PlmInstr_CollectAmmoPowerBombTank(const uint8 *plmp, uint16 k) {  // 0x8489FB
  uint16 t = GET_WORD(plmp);
  bool first = samus_max_power_bombs == 0;
  samus_max_power_bombs += t;
  samus_power_bombs += t;
  AddPowerBombsToHudTilemap();
  PlayRoomMusicTrackAfterAFrames(0x168);
  if (first)
    DisplayMessageBox(4);
  return plmp + 2;
}

const uint8 *PlmInstr_SetLinkReg(const uint8 *plmp, uint16 k) {  // 0x848A24
  plm_instruction_list_link_reg[k >> 1] = GET_WORD(plmp);
  return plmp + 2;
}

const uint8 *PlmInstr_Call(const uint8 *plmp, uint16 k) {  // 0x848A2E
  plm_instruction_list_link_reg[k >> 1] = plmp - RomBankBase(0x84) + 2;
  return INSTRB_RETURN_ADDR(GET_WORD(plmp));
}

const uint8 *PlmInstr_Return(const uint8 *plmp, uint16 k) {  // 0x848A3A
  return INSTRB_RETURN_ADDR(plm_instruction_list_link_reg[k >> 1]);
}

const uint8 *PlmInstr_GotoIfDoorBitSet(const uint8 *plmp, uint16 k) {  // 0x848A72
  uint16 v2 = plm_room_arguments[k >> 1];
  if (sign16(v2))
    return plmp + 2;
  int idx = PrepareBitAccess(v2);
  if (!sign16(v2) && (bitmask & opened_door_bit_array[idx]) != 0)
    return INSTRB_RETURN_ADDR(GET_WORD(plmp));
  else
    return plmp + 2;
}

const uint8 *PlmInstr_IncrementDoorHitCounterAndJGE(const uint8 *plmp, uint16 k) {  // 0x848A91
  int v2 = k >> 1;
  if ((uint8)++plm_variables[v2] < plmp[0])
    return plmp + 3;
  uint16 v5 = plm_room_arguments[v2];
  if (!sign16(v5)) {
    int idx = PrepareBitAccess(v5);
    opened_door_bit_array[idx] |= bitmask;
    plm_room_arguments[v2] = WORD(opened_door_bit_array[idx]) | 0x8000;
  }
  plm_pre_instrs[v2] = addr_PlmPreInstr_Empty4;
  return PlmInstr_Goto(plmp + 1, k);
}

const uint8 *PlmInstr_IncrementArgumentAndJGE(const uint8 *plmp, uint16 k) {  // 0x848ACD
  uint8 v2 = *((uint8 *)plm_room_arguments + k) + 1;
  if (v2 >= plmp[0]) {
    int v4 = k >> 1;
    plm_room_arguments[v4] = -1;
    plm_pre_instrs[v4] = addr_locret_848AE0;
    return PlmInstr_Goto(plmp + 1, k);
  } else {
    plm_room_arguments[k >> 1] = v2;
    return plmp + 3;
  }
}

const uint8 *PlmInstr_SetBTS(const uint8 *plmp, uint16 k) {  // 0x848AF1
  BTS[plm_block_indices[k >> 1] >> 1] = plmp[0];
  return plmp + 1;
}

const uint8 *PlmInstr_DrawPlmBlock(const uint8 *plmp, uint16 k) {  // 0x848B17
  int v2 = k >> 1;
  uint16 v3 = plm_variable[v2];
  level_data[plm_block_indices[v2] >> 1] = v3;
  custom_draw_instr_plm_block = v3;
  custom_draw_instr_num_blocks = 1;
  custom_draw_instr_zero_terminator = 0;
  plm_instruction_timer[v2] = 1;
  plm_instruction_draw_ptr[v2] = ADDR16_OF_RAM(custom_draw_instr_num_blocks);
  plm_instr_list_ptrs[v2] = plmp - RomBankBase(0x84);
  ProcessPlmDrawInstruction(k);
  uint16 v4 = plm_id;
  CalculatePlmBlockCoords(plm_id);
  DrawPlm(v4);
  return 0;
}

const uint8 *PlmInstr_ProcessAirScrollUpdate(const uint8 *plmp, uint16 k) {  // 0x848B55
  plm_variable[k >> 1] = 0;
  const uint8 *v5 = RomPtr_8F(plm_room_arguments[k >> 1]);
  while (1) {
    if (v5[0] & 0x80)
      break;
    scrolls[v5[0]] = v5[1];
    v5 += 2;
  }
  int v7 = plm_block_indices[k >> 1] >> 1;
  level_data[v7] = level_data[v7] & 0xFFF | 0x3000;
  return plmp;
}

const uint8 *PlmInstr_ProcessSolidScrollUpdate(const uint8 *plmp, uint16 k) {  // 0x848B93
  plm_variable[k >> 1] = 0;
  const uint8 *v5 = RomPtr_8F(plm_room_arguments[k >> 1]);
  while (1) {
    if (v5[0] & 0x80)
      break;
    scrolls[v5[0]] = v5[1];
    v5 += 2;
  }
  int v7 = plm_block_indices[k >> 1] >> 1;
  level_data[v7] = level_data[v7] & 0xFFF | 0xB000;
  return plmp;
}

const uint8 *PlmInstr_QueueMusic(const uint8 *plmp, uint16 k) {  // 0x848BD1
  QueueMusic_Delayed8(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_ClearMusicQueueAndQueueTrack(const uint8 *plmp, uint16 k) {  // 0x848BDD
  for (int i = 14; i >= 0; i -= 2) {
    int v3 = i >> 1;
    music_queue_track[v3] = 0;
    music_queue_delay[v3] = 0;
  }
  music_queue_read_pos = music_queue_write_pos;
  music_timer = 0;
  music_entry = 0;
  QueueMusic_Delayed8(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx1_Max6(const uint8 *plmp, uint16 k) {  // 0x848C07
  QueueSfx1_Max6(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx2_Max6(const uint8 *plmp, uint16 k) {  // 0x848C10
  QueueSfx2_Max6(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx3_Max6(const uint8 *plmp, uint16 k) {  // 0x848C19
  QueueSfx3_Max6(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx1_Max15(const uint8 *plmp, uint16 k) {  // 0x848C22
  QueueSfx1_Max15(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx2_Max15(const uint8 *plmp, uint16 k) {  // 0x848C2B
  QueueSfx2_Max15(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx3_Max15(const uint8 *plmp, uint16 k) {  // 0x848C34
  QueueSfx3_Max15(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx1_Max3(const uint8 *plmp, uint16 k) {  // 0x848C3D
  QueueSfx1_Max3(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx2_Max3(const uint8 *plmp, uint16 k) {  // 0x848C46
  QueueSfx2_Max3(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx_Max3(const uint8 *plmp, uint16 k) {  // 0x848C4F
  QueueSfx3_Max3(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx1_Max9(const uint8 *plmp, uint16 k) {  // 0x848C58
  QueueSfx1_Max9(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx2_Max9(const uint8 *plmp, uint16 k) {  // 0x848C61
  QueueSfx2_Max9(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx3_Max9(const uint8 *plmp, uint16 k) {  // 0x848C6A
  QueueSfx3_Max9(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx1_Max1(const uint8 *plmp, uint16 k) {  // 0x848C73
  QueueSfx1_Max1(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx2_Max1(const uint8 *plmp, uint16 k) {  // 0x848C7C
  QueueSfx2_Max1(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_QueueSfx3_Max1(const uint8 *plmp, uint16 k) {  // 0x848C85
  QueueSfx3_Max1(plmp[0]);
  return plmp + 1;
}

const uint8 *PlmInstr_ActivateMapStation(const uint8 *plmp, uint16 k) {  // 0x848C8F
  *(unaligned_uint16 *)&map_station_byte_array[area_index] |= 0xFF;
  DisplayMessageBox(0x14);
  has_area_map = 1;
  return plmp;
}

const uint8 *PlmInstr_ActivateEnergyStation(const uint8 *plmp, uint16 k) {  // 0x848CAF
  g_hud_refill_preview = 0;
  samus_health = samus_max_health;
  samus_reserve_health = samus_max_reserve_health;
  DisplayMessageBox(0x15);
  CallSomeSamusCode(1);
  return plmp;
}

const uint8 *PlmInstr_ActivateMissileStation(const uint8 *plmp, uint16 k) {  // 0x848CD0
  g_hud_refill_preview = 0;
  samus_missiles = samus_max_missiles;
  samus_super_missiles = samus_max_super_missiles;
  samus_power_bombs = samus_max_power_bombs;
  DisplayMessageBox(0x16);
  CallSomeSamusCode(1);
  return plmp;
}

const uint8 *PlmInstr_ActivateSaveStationAndGotoIfNo(const uint8 *plmp, uint16 k) {  // 0x848CF1
  int r = DisplayMessageBox_Poll(23);
  if (r < 0)
    return plmp - 2; // restart plm instr
  if (r == 2)
    return INSTRB_RETURN_ADDR(GET_WORD(plmp));
  SpawnEprojWithRoomGfx(addr_kEproj_SaveStationElectricity, 0);
  load_station_index = plm_room_arguments[plm_id >> 1] & 7;
  PrepareBitAccess(load_station_index);
  used_save_stations_and_elevators[2 * area_index] |= bitmask;
  SaveToSram(selected_save_slot);
  return plmp + 2;
}

const uint8 *PlmInstr_GotoIfSamusNear(const uint8 *plmp, uint16 k) {  // 0x848D41
  CalculatePlmBlockCoords(k);
  uint8 v2 = abs16((samus_x_pos >> 4) - plm_x_block);
  uint8 v4 = abs16((samus_y_pos >> 4) - plm_y_block);
  if (v2 <= plmp[0] && v4 <= plmp[1])
    return INSTRB_RETURN_ADDR(GET_WORD(plmp + 2));
  else
    return plmp + 4;
}

static void PartiallyQueueVramForSingleScreenPlm(uint16 a, uint16 k, uint16 r20, uint16 r28) {  // 0x849220
  VramWriteEntry *ent = gVramWriteEntry(k);
  ent->vram_dst = r28 | a;
  uint16 size = 4 * r20;
  VoidP base = plm_draw_tilemap_index + 0xC6C8;
  ent[0].size = size;
  ent[1].size = size;
  ent[0].src = (LongPtr){ base, 126 };
  ent[1].src = (LongPtr){ base + size, 126 };
  // R0/R6 assignments move to caller
}

static void CalculatePlmDrawTilemapVramDst(uint16 k, uint16 r9, uint16 r12, uint16 r20, uint16 r24, uint16 r26, uint16 r28) {  // 0x8491DC
  uint16 a;
  uint16 prod = (r26 & 0xF) * 0x40;
  uint16 v1 = r24 & 0x1F;
  if (v1 >= 0x10) {
    a = prod + r12 + 2 * v1;
    if ((bg1_x_offset & 0x100) != 0)
      a -= 1024;
  } else {
    a = prod + r9 + 2 * v1;
    if ((bg1_x_offset & 0x100) != 0)
      a += 1024;
  }
  PartiallyQueueVramForSingleScreenPlm(a, k, r20, r28);
}

void DrawPlm(uint16 k) {  // 0x848DAA
  int16 v2;
  int16 v5;
  int16 v8;
  VramWriteEntry *v10;
  VoidP v12;
  VoidP v13;
  VramWriteEntry *v15;
  int16 v18;
  int16 v20;
  bool v23; // sf
  VramWriteEntry *v25;
  int16 v28;
  int16 v31;
  uint16 v35, r26, r22;
  uint16 a, r24;
  uint16 r20, r18;
  uint16 r9 = addr_unk_605000;
  uint16 r12 = addr_unk_6053E0;
  uint16 v1 = plm_instruction_draw_ptr[k >> 1];
  uint16 x = plm_x_block;
  uint16 y = plm_y_block;
  uint16 r3;
  //LongPtr r0, r6;
  unaligned_uint16 *r0, *r6;
LABEL_2:
  r26 = layer1_y_pos >> 4;
  if (sign16((layer1_y_pos >> 4) + 15 - y))
    return;
  v2 = *(unaligned_uint16 *)RomPtr_84orRAM(v1);
  if (v2 < 0) {
    r20 = v2 & 0x7FFF;
    if (layer1_x_pos >> 4 == x || (int16)((layer1_x_pos >> 4) - x) < 0) {
      v20 = (layer1_x_pos >> 4) + 17;
      if (v20 != x && (int16)(v20 - x) >= 0) {
        r24 = x;
        r18 = 0;
        r22 = r26 + 16;
        if ((int16)(r26 - y) < 0) {
          r26 = y;
        } else {
          r18 = r26 - y;
          if (sign16(y + r20 - r26))
            return;
          bool v21 = r20 == r18;
          bool v22 = (int16)(r20 - r18) < 0;
          r20 -= r18;
          if (v22)
            Unreachable();
          if (v21)
            return;
        }
        r22 = r20 + r26 - r22;
        if ((r22 & 0x8000) != 0 || (v23 = (int16)(r20 - r22) < 0, (r20 -= r22) != 0) && !v23) {
          v35 = k;
          uint16 v24;
          v24 = vram_write_queue_tail;
          if ((int16)(vram_write_queue_tail - 240) < 0
              && !sign16(((uint16)(512 - plm_draw_tilemap_index) >> 3) - r20)) {
            CalculatePlmDrawTilemapVramDst(vram_write_queue_tail, r9, r12, r20, r24, r26, 0x8000);
            v25 = gVramWriteEntry(v24);
            v25[1].vram_dst = v25[0].vram_dst + 1;
            r0 = (unaligned_uint16 *)(g_ram + v25[0].src.addr);
            r6 = (unaligned_uint16 *)(g_ram + v25[1].src.addr);
            vram_write_queue_tail = v24 + 14;
            r18 *= 2;
            r3 = r18 + v1 + 2;
            uint16 v26;
            v26 = 0;
            while (1) {
              x = *(unaligned_uint16 *)RomPtr_84orRAM(r3);
              uint16 v27, v29;
              v27 = x & 0x3FF;
              v28 = x & 0xC00;
              if ((x & 0xC00) != 0) {
                if (v28 == 1024) {
                  r0[v26 >> 1] = tile_table.tables[v27].top_right ^ 0x4000;
                  r6[v26 >> 1] = tile_table.tables[v27].top_left ^ 0x4000;
                  v29 = v26 + 2;
                  r0[v29 >> 1] = tile_table.tables[v27].bottom_right ^ 0x4000;
                  r6[v29 >> 1] = tile_table.tables[v27].bottom_left ^ 0x4000;
                } else if (v28 == 2048) {
                  r0[v26 >> 1] = tile_table.tables[v27].bottom_left ^ 0x8000;
                  r6[v26 >> 1] = tile_table.tables[v27].bottom_right ^ 0x8000;
                  v29 = v26 + 2;
                  r0[v29 >> 1] = tile_table.tables[v27].top_left ^ 0x8000;
                  r6[v29 >> 1] = tile_table.tables[v27].top_right ^ 0x8000;
                } else {
                  r0[v26 >> 1] = tile_table.tables[v27].bottom_right ^ 0xC000;
                  r6[v26 >> 1] = tile_table.tables[v27].bottom_left ^ 0xC000;
                  v29 = v26 + 2;
                  r0[v29 >> 1] = tile_table.tables[v27].top_right ^ 0xC000;
                  r6[v29 >> 1] = tile_table.tables[v27].top_left ^ 0xC000;
                }
              } else {
                r0[v26 >> 1] = tile_table.tables[v27].top_left;
                r6[v26 >> 1] = tile_table.tables[v27].top_right;
                v29 = v26 + 2;
                r0[v29 >> 1] = tile_table.tables[v27].bottom_left;
                r6[v29 >> 1] = tile_table.tables[v27].bottom_right;
              }
              v26 = v29 + 2;
              ++r3;
              ++r3;
              plm_draw_tilemap_index += 8;
              if (!sign16(plm_draw_tilemap_index - 512))
                break;
              if (!--r20) {
LABEL_70:
                k = v35;
                uint16 addr = r3;
                if ((r22 & 0x8000) == 0)
                  addr = r3 + 2 * r22;
                v31 = *(unaligned_uint16 *)RomPtr_84orRAM(addr);
                if (v31) {
                  x = plm_x_block + (int8)v31;
                  uint16 v32 = addr + 1;
                  y = plm_y_block + (int8)*RomPtr_84orRAM(v32);
                  v1 = v32 + 1;
                  goto LABEL_2;
                }
                return;
              }
            }
          }
        }
      }
    }
  } else {
    r20 = v2 & 0x7FFF;
    if (sign16(y - r26))
      return;
    r26 = y;
    r18 = 0;
    r24 = x;
    r22 = ((uint16)(layer1_x_pos + 15) >> 4) - 1;
    if ((int16)(r22 - x) >= 0 && r22 != x) {
      r18 = r22 - x;
      if (x + r20 == r22 || (int16)(x + r20 - r22) < 0)
        return;
      r20 -= r18;
      r24 = r22;
    }
    r22 += 17;
    if (!sign16(r22 - x)) {
      r22 = r20 + r24 - 1 - r22;
      if ((r22 & 0x8000) != 0 || (r20 -= r22) != 0) {
        v35 = k;
        uint16 v3 = vram_write_queue_tail;
        if ((int16)(vram_write_queue_tail - 480) < 0
            && !sign16(((uint16)(512 - plm_draw_tilemap_index) >> 3) - r20)) {
          uint16 prod = (r26 & 0xF) * 0x40;
          uint16 v4 = r24 & 0x1F;
          if (v4 >= 0x10) {
            v8 = r12 + 2 * v4;
            a = prod + v8;
            if ((bg1_x_offset & 0x100) != 0)
              a -= 1024;
          } else {
            v5 = r9 + 2 * v4;
            uint16 RegWord = prod;
            a = RegWord + v5;
            if ((bg1_x_offset & 0x100) != 0)
              a += 1024;
          }
          x = 2 * r20;
          uint16 R34 = a & 0x1F;
          if (((2 * r20 + (a & 0x1F) - 1) & 0xFFE0) != 0) {
            if ((int16)(v3 - 228) >= 0 || (int16)(32 - R34) < 0)
              return;
            uint16 v9 = 2 * (32 - R34);
            v10 = gVramWriteEntry(v3);
            v10->size = v9;
            v10[2].size = v9;
            v10[0].vram_dst = a;
            v10[1].vram_dst = a & 0xFFE0 ^ 0x400;
            v10[3].vram_dst = v10[1].vram_dst + 32;
            v10[2].vram_dst = v10->vram_dst + 32;
            x = 4 * r20;
            uint16 v11 = 4 * r20 - v10->size;
            v10[1].size = v11;
            v10[3].size = v11;
            v12 = plm_draw_tilemap_index - 14648;
            v10->src.addr = plm_draw_tilemap_index - 14648;
            r0 = (unaligned_uint16 *)(g_ram + v12);
            v13 = v10->size + v12;
            v10[1].src.addr = v13;
            uint16 v14 = v10[1].size + v13;
            v10[2].src.addr = v14;
            r6 = (unaligned_uint16 *)(g_ram + v14);
            v10[3].src.addr = v10[2].size + v14;
            v10->src.bank = 126;
            v10[1].src.bank = 126;
            v10[2].src.bank = 126;
            v10[3].src.bank = 126;
            vram_write_queue_tail = v3 + 28;
          } else {
            PartiallyQueueVramForSingleScreenPlm(a, v3, r20, 0);
            v15 = gVramWriteEntry(v3);
            v15[1].vram_dst = v15[0].vram_dst + 32;
            r0 = (unaligned_uint16 *)(g_ram + v15[0].src.addr);
            r6 = (unaligned_uint16 *)(g_ram + v15[1].src.addr);
            vram_write_queue_tail = v3 + 14;
          }
          r18 *= 2;
          r3 = r18 + v1 + 2;
          uint16 v16 = 0;
          while (1) {
            x = *(unaligned_uint16 *)RomPtr_84orRAM(r3);
            uint16 v17 = x & 0x3FF, v19;
            v18 = x & 0xC00;
            if ((x & 0xC00) != 0) {
              if (v18 == 1024) {
                r0[v16 >> 1] = tile_table.tables[v17].top_right ^ 0x4000;
                r6[v16 >> 1] = tile_table.tables[v17].bottom_right ^ 0x4000;
                v19 = v16 + 2;
                r0[v19 >> 1] = tile_table.tables[v17].top_left ^ 0x4000;
                r6[v19 >> 1] = tile_table.tables[v17].bottom_left ^ 0x4000;
              } else if (v18 == 2048) {
                r0[v16 >> 1] = tile_table.tables[v17].bottom_left ^ 0x8000;
                r6[v16 >> 1] = tile_table.tables[v17].top_left ^ 0x8000;
                v19 = v16 + 2;
                r0[v19 >> 1] = tile_table.tables[v17].bottom_right ^ 0x8000;
                r6[v19 >> 1] = tile_table.tables[v17].top_right ^ 0x8000;
              } else {
                r0[v16 >> 1] = tile_table.tables[v17].bottom_right ^ 0xC000;
                r6[v16 >> 1] = tile_table.tables[v17].top_right ^ 0xC000;
                v19 = v16 + 2;
                r0[v19 >> 1] = tile_table.tables[v17].bottom_left ^ 0xC000;
                r6[v19 >> 1] = tile_table.tables[v17].top_left ^ 0xC000;
              }
            } else {
              r0[v16 >> 1] = tile_table.tables[v17].top_left;
              r6[v16 >> 1] = tile_table.tables[v17].bottom_left;
              v19 = v16 + 2;
              r0[v19 >> 1] = tile_table.tables[v17].top_right;
              r6[v19 >> 1] = tile_table.tables[v17].bottom_right;
            }
            v16 = v19 + 2;
            r3 += 2;
            plm_draw_tilemap_index += 8;
            if (!sign16(plm_draw_tilemap_index - 512))
              break;
            if (!--r20)
              goto LABEL_70;
          }
        }
      }
    }
  }
}

const uint8 *PlmInstr_MovePlmDownOneBlock(const uint8 *plmp, uint16 k) {  // 0x84AB00
  plm_block_indices[k >> 1] += 2 * room_width_in_blocks;
  return plmp;
}

uint8 PlmSetup_CrumbleBotwoonWall(uint16 j) {  // 0x84AB28
  plm_instruction_timer[j >> 1] = 64;
  return 0;
}

const uint8 *PlmInstr_Scroll_0_1_Blue(const uint8 *plmp, uint16 k) {  // 0x84AB51
  *(unaligned_uint16 *)scrolls = 257;
  return plmp;
}

const uint8 *PlmInstr_MovePlmDownOneBlock_0(const uint8 *plmp, uint16 k) {  // 0x84AB59
  plm_block_indices[k >> 1] += 2 * room_width_in_blocks;
  return plmp;
}

const uint8 *PlmInstr_ABD6(const uint8 *plmp, uint16 k) {  // 0x84ABD6
  plm_block_indices[k >> 1] += 2;
  return plmp;
}

void PlmPreInstr_PositionSamusAndInvincible(uint16 k) {  // 0x84AC89
  int v1 = k >> 1;
  samus_x_pos = plm_variable[v1];
  samus_y_pos = plm_variables[v1];
  samus_invincibility_timer |= 0x10;
}

const uint8 *PlmInstr_DealDamage_2(const uint8 *plmp, uint16 k) {  // 0x84AC9D
  samus_periodic_damage += 2;
  return plmp;
}

const uint8 *PlmInstr_GiveInvincibility(const uint8 *plmp, uint16 k) {  // 0x84ACB1
  samus_invincibility_timer = 48;
  return plmp;
}

const uint8 *PlmInstr_Draw0x38FramesOfRightTreadmill(const uint8 *plmp, uint16 k) {  // 0x84AD43
  WriteRowOfLevelDataBlockAndBTS(k, 0x30ff, 0x8, 0x38);
  return plmp;
}

const uint8 *PlmInstr_Draw0x38FramesOfLeftTreadmill(const uint8 *plmp, uint16 k) {  // 0x84AD58
  WriteRowOfLevelDataBlockAndBTS(k, 0x30ff, 0x9, 0x38);
  return plmp;
}

const uint8 *PlmInstr_GotoIfSamusHealthFull(const uint8 *plmp, uint16 k) {  // 0x84AE35
  if (samus_max_health != samus_health ||
      samus_max_reserve_health != samus_reserve_health)
    return plmp + 2;
  CallSomeSamusCode(1);
  return INSTRB_RETURN_ADDR(GET_WORD(plmp));
}

const uint8 *PlmInstr_GotoIfMissilesFull(const uint8 *plmp, uint16 k) {  // 0x84AEBF
  if (samus_max_missiles != samus_missiles ||
      samus_max_super_missiles != samus_super_missiles ||
      samus_max_power_bombs != samus_power_bombs)
    return plmp + 2;
  CallSomeSamusCode(1);
  return INSTRB_RETURN_ADDR(GET_WORD(plmp));
}

const uint8 *PlmInstr_PlaceSamusOnSaveStation(const uint8 *plmp, uint16 k) {  // 0x84B00E
  samus_x_pos = (samus_x_pos + 8) & 0xFFF0;
  MakeSamusFaceForward();
  return plmp;
}

const uint8 *PlmInstr_DisplayGameSavedMessageBox(const uint8 *plmp, uint16 k) {  // 0x84B024
  DisplayMessageBox(0x18);
  return plmp;
}

const uint8 *PlmInstr_EnableMovementAndSetSaveStationUsed(const uint8 *plmp, uint16 k) {  // 0x84B030
  CallSomeSamusCode(1);
  save_station_lockout_flag = 1;
  return plmp;
}

uint8 PlmSetup_SetrupWreckedShipEntrance(uint16 j) {  // 0x84B04A
  int16 v2;

  uint16 v1 = plm_block_indices[j >> 1];
  v2 = 56;
  do {
    level_data[v1 >> 1] = 255;
    v1 += 2;
    --v2;
  } while (v2);
  return 0;
}

uint8 PlmSetup_BTS_Brinstar_0x80_Floorplant(uint16 j) {  // 0x84B0DC
  if (((samus_y_radius + samus_y_pos - 1) & 0xF) == 15) {
    int v1 = plm_block_indices[j >> 1] >> 1;
    level_data[v1] &= 0x8FFF;
    int v2 = j >> 1;
    plm_variable[v2] = samus_x_pos;
    plm_variables[v2] = samus_y_pos - 1;
  } else {
    plm_header_ptr[j >> 1] = 0;
  }
  return 0;
}

uint8 PlmSetup_BTS_Brinstar_0x81_Ceilingplant(uint16 j) {  // 0x84B113
  if (((samus_y_pos - samus_y_radius) & 0xF) != 0) {
    plm_header_ptr[j >> 1] = 0;
  } else {
    int v1 = plm_block_indices[j >> 1] >> 1;
    level_data[v1] &= 0x8FFF;
    int v2 = j >> 1;
    plm_variable[v2] = samus_x_pos;
    plm_variables[v2] = samus_y_pos + 1;
  }
  return 0;
}

// Frames from the start of PLM instruction list [ptr] until it executes the instruction [activate]: 1 (initial timer) plus the
// timers of the draw entries before it. Returns 0 (unknown) if the list holds anything else, so the caller falls back.
static uint16 StationFramesUntilActivate(uint16 ptr, uint16 activate) {
  const uint8 *base = RomBankBase(0x84);
  uint32 frames = 1;
  for (int n = 0; n < 32; n++) {
    uint16 w = GET_WORD(base + ptr);
    if (!(w & 0x8000)) {  // draw entry: timer, draw instruction pointer
      frames += w;
      ptr += 4;
      continue;
    }
    if (w == activate)
      return frames < 0xFFFF ? frames : 0;
    ptr += 2;
    switch (w) {
    case 0x86C1: case 0x8A24: case 0xAE35: case 0xAEBF:  // pre-instruction, link, health/ammo full checks: word argument
      ptr += 2;
      break;
    case 0x86CA:  // clear pre-instruction: no argument
      break;
    case 0x8C07: case 0x8C10: case 0x8C19: case 0x8C46: case 0x8C7C:  // queue sound: byte argument
      ptr += 1;
      break;
    default:  // sleep, goto, call, return, delete, ...: the animation length can't be read linearly
      return 0;
    }
  }
  return 0;
}

uint8 ActivateStationIfSamusCannonLinedUp(uint16 a, uint16 j) {  // 0x84B146
  uint16 v2 = 78;
  while (a != plm_block_indices[v2 >> 1]) {
    v2 -= 2;
    if ((v2 & 0x8000) != 0)
      goto LABEL_7;
  }
  CalculatePlmBlockCoords(plm_id);
  if (((uint16)(16 * plm_y_block) | 0xB) == samus_y_pos) {
    int v3 = v2 >> 1;
    plm_instr_list_ptrs[v3] = plm_instruction_list_link_reg[v3];
    plm_instruction_timer[v3] = 1;
    // Samus has connected: let the HUD counters count up during the refill animation, finishing when the station
    // activates. Display only; the real values are set by the activate instruction at the original point, so the PLM lists
    // and their health/ammo polls are unchanged.
    if (plm_header_ptr[v3] == 0xB6DF)
      HudRefillPreviewStart(1, StationFramesUntilActivate(plm_instr_list_ptrs[v3], fnPlmInstr_ActivateEnergyStation & 0xFFFF));
    else if (plm_header_ptr[v3] == 0xB6EB)
      HudRefillPreviewStart(2, StationFramesUntilActivate(plm_instr_list_ptrs[v3], fnPlmInstr_ActivateMissileStation & 0xFFFF));
    CallSomeSamusCode(6);
    return 1;
  }
LABEL_7:
  plm_header_ptr[j >> 1] = 0;
  return 1;
}

uint8 PlmSetup_B6D3_MapStation(uint16 j) {  // 0x84B18B
  int v1 = j >> 1;
  int v2 = plm_block_indices[v1] >> 1;
  level_data[v2] = level_data[v2] & 0xFFF | 0x8000;
  if (map_station_byte_array[area_index]) {
    plm_instr_list_ptrs[v1] = addr_word_84AD76;
  } else {
    WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] + 2, 0xB047);
    WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] - 4, 0xB048);
  }
  return 0;
}

uint8 PlmSetup_Bts47_MapStationRightAccess(uint16 j) {  // 0x84B1C8
  if ((samus_collision_direction & 0xF) == 0 && samus_pose == kPose_8A_FaceL_Ranintowall && (samus_pose_x_dir & 4) != 0)
    return ActivateStationIfSamusCannonLinedUp(plm_block_indices[j >> 1] - 2, j);
  plm_header_ptr[j >> 1] = 0;
  return 1;
}

uint8 PlmSetup_Bts4_MapStationLeftAccess(uint16 j) {  // 0x84B1F0
  if ((samus_collision_direction & 0xF) == 1 && samus_pose == kPose_89_FaceR_Ranintowall && (samus_pose_x_dir & 8) != 0)
    return ActivateStationIfSamusCannonLinedUp(plm_block_indices[j >> 1] + 4, j);
  plm_header_ptr[j >> 1] = 0;
  return 1;
}

uint8 PlmSetup_PlmB6DF_EnergyStation(uint16 j) {  // 0x84B21D
  int v1 = j >> 1;
  int v2 = plm_block_indices[v1] >> 1;
  level_data[v2] = level_data[v2] & 0xFFF | 0x8000;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] + 2, 0xB049);
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] - 2, FUNC16(PlmSetup_SetrupWreckedShipEntrance));
  return 0;
}

uint8 PlmSetup_PlmB6EB_EnergyStation(uint16 j) {  // 0x84B245
  int v1 = j >> 1;
  int v2 = plm_block_indices[v1] >> 1;
  level_data[v2] = level_data[v2] & 0xFFF | 0x8000;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] + 2, 0xB04B);
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] - 2, 0xB04C);
  return 0;
}

uint8 PlmSetup_B6E3_EnergyStationRightAccess(uint16 j) {  // 0x84B26D
  if ((samus_collision_direction & 0xF) != 0
      || samus_pose != kPose_8A_FaceL_Ranintowall
      || (samus_pose_x_dir & 4) == 0
      || (samus_health == samus_max_health &&
          samus_reserve_health == samus_max_reserve_health)) {
    plm_header_ptr[j >> 1] = 0;
    return 1;
  } else {
    return ActivateStationIfSamusCannonLinedUp(plm_block_indices[j >> 1] - 2, j);
  }
}

uint8 PlmSetup_B6E7_EnergyStationLeftAccess(uint16 j) {  // 0x84B29D
  if ((samus_collision_direction & 0xF) == 1
      && samus_pose == kPose_89_FaceR_Ranintowall
      && (samus_pose_x_dir & 8) != 0
      && (samus_health != samus_max_health ||
          samus_reserve_health != samus_max_reserve_health)) {
    return ActivateStationIfSamusCannonLinedUp(plm_block_indices[j >> 1] + 2, j);
  }
  plm_header_ptr[j >> 1] = 0;
  return 1;
}

uint8 PlmSetup_B6EF_MissileStationRightAccess(uint16 j) {  // 0x84B2D0
  if ((samus_collision_direction & 0xF) != 0
      || samus_pose != kPose_8A_FaceL_Ranintowall
      || (samus_pose_x_dir & 4) == 0
      || (samus_missiles == samus_max_missiles &&
          samus_super_missiles == samus_max_super_missiles &&
          samus_power_bombs == samus_max_power_bombs)) {
    plm_header_ptr[j >> 1] = 0;
    return 1;
  }
  return ActivateStationIfSamusCannonLinedUp(plm_block_indices[j >> 1] - 2, j);
}

uint8 PlmSetup_B6F3_MissileStationLeftAccess(uint16 j) {  // 0x84B300
  if ((samus_collision_direction & 0xF) == 1
      && samus_pose == kPose_89_FaceR_Ranintowall
      && (samus_pose_x_dir & 8) != 0
      && (samus_missiles != samus_max_missiles ||
          samus_super_missiles != samus_max_super_missiles ||
          samus_power_bombs != samus_max_power_bombs)) {
    return ActivateStationIfSamusCannonLinedUp(plm_block_indices[j >> 1] + 2, j);
  } else {
    plm_header_ptr[j >> 1] = 0;
    return 1;
  }
}

void DeletePlm(uint16 j) {  // 0x84B333
  plm_header_ptr[j >> 1] = 0;
}

uint8 PlmSetup_B638_Rightwards_Extension(uint16 j) {  // 0x84B33A
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0x50FF);
  DeletePlm(j);
  return 0;
}

uint8 PlmSetup_B63F_Leftwards_Extension(uint16 j) {  // 0x84B345
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0x5001);
  DeletePlm(j);
  return 0;
}

uint8 PlmSetup_B643_Downwards_Extension(uint16 j) {  // 0x84B350
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xD0FF);
  DeletePlm(j);
  return 0;
}

uint8 PlmSetup_B647_Upwards_Extension(uint16 j) {  // 0x84B35B
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xD001);
  DeletePlm(j);
  return 0;
}

void SkipDebugDrawInstructionsForScrollPlms(uint16 j) {  // 0x84B366
  plm_instr_list_ptrs[j >> 1] += 4;
}

uint8 PlmSetup_B703_ScrollPLM(uint16 j) {  // 0x84B371
  int v1 = j >> 1;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1], 0x3046);
  plm_variable[v1] = 0;
  SkipDebugDrawInstructionsForScrollPlms(j);
  return 0;
}

uint8 PlmSetup_B707_SolidScrollPLM(uint16 j) {  // 0x84B382
  int v1 = j >> 1;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1], 0xB046);
  plm_variable[v1] = 0;
  SkipDebugDrawInstructionsForScrollPlms(j);
  return 0;
}

uint8 PlmSetup_B6FF_ScrollBlockTouch(uint16 j) {  // 0x84B393
  int v1 = j >> 1;
  uint16 v2 = plm_block_indices[v1];
  plm_block_indices[v1] = 0;
  uint16 v3 = 78;
  while (v2 != plm_block_indices[v3 >> 1]) {
    v3 -= 2;
    if ((v3 & 0x8000) != 0) {
      while (1)
        ;
    }
  }
  int v4 = v3 >> 1;
  if ((plm_variable[v4] & 0x8000) == 0) {
    plm_variable[v4] = 0x8000;
    ++plm_instr_list_ptrs[v4];
    ++plm_instr_list_ptrs[v4];
    plm_instruction_timer[v4] = 1;
  }
  return 0;
}

uint8 PlmSetup_DeactivatePlm(uint16 j) {  // 0x84B3C1
  int v1 = plm_block_indices[j >> 1] >> 1;
  level_data[v1] &= 0x8FFF;
  return 0;
}

uint8 PlmSetup_ReturnCarryClear(uint16 j) {  // 0x84B3D0
  return 0;
}

uint8 PlmSetup_ReturnCarrySet(uint16 j) {  // 0x84B3D2
  return 1;
}

uint8 PlmSetup_D094_EnemyBreakableBlock(uint16 j) {  // 0x84B3D4
  int v1 = plm_block_indices[j >> 1] >> 1;
  level_data[v1] &= 0xFFF;
  return 0;
}

uint8 UNUSED_sub_84B3E3(uint16 j) {  // 0x84B3E3
  assert(0);
  return 0;
}

uint8 PlmSetup_B70F_IcePhysics(uint16 j) {  // 0x84B3EB
  if (((samus_y_radius + samus_y_pos - 1) & 0xF) == 7 || ((samus_y_radius + samus_y_pos - 1) & 0xF) == 15) {
    *(unaligned_uint16 *)&samus_x_decel_mult = 16;
  }
  return 0;
}

static Func_Y_V *const kPlmSetup_QuicksandSurface[4] = {  // 0x84B408
  PlmSetup_QuicksandSurface_0,
  PlmSetup_QuicksandSurface_1,
  PlmSetup_QuicksandSurface_2,
  PlmSetup_QuicksandSurface_0,
};

static const uint16 g_word_84B48B[2] = { 0x200, 0x200 };
static const uint16 g_word_84B48F[2] = { 0x120, 0x100 };
static const uint16 g_word_84B493[2] = { 0x280, 0x380 };

uint8 PlmSetup_QuicksandSurface(uint16 j) {

  samus_has_momentum_flag = 0;
  speed_boost_counter = 0;
  samus_echoes_sound_flag = 0;
  samus_x_extra_run_subspeed = 0;
  samus_x_extra_run_speed = 0;
  samus_x_base_subspeed &= ~0x8000;
  samus_x_base_speed = 0;
  uint16 v1 = 0;
  if ((equipped_items & 0x20) != 0)
    v1 = 2;
  if (!inside_block_reaction_samus_point)
    kPlmSetup_QuicksandSurface[samus_y_dir & 3](v1);
  return 0;
}

void PlmSetup_QuicksandSurface_0(uint16 j) {  // 0x84B447
  samus_y_subspeed = 0;
  samus_y_speed = 0;
  extra_samus_y_subdisplacement = 0;
  extra_samus_y_displacement = 0;
  *(unaligned_uint16 *)((uint8*)&extra_samus_y_subdisplacement  + 1) = g_word_84B48F[j >> 1];
}

void PlmSetup_QuicksandSurface_1(uint16 j) {  // 0x84B45A
  int v1 = j >> 1;
  if (g_word_84B493[v1] < *(unaligned_uint16 *)((uint8*)&samus_y_subspeed  + 1)) {
    samus_y_subspeed = 0;
    samus_y_speed = 0;
    *(unaligned_uint16 *)((uint8*)&samus_y_subspeed  + 1) = g_word_84B493[v1];
  }
  extra_samus_y_subdisplacement = 0;
  extra_samus_y_displacement = 0;
  *(unaligned_uint16 *)((uint8*)&extra_samus_y_subdisplacement  + 1) = g_word_84B48B[v1];
}

void PlmSetup_QuicksandSurface_2(uint16 j) {  // 0x84B47B
  extra_samus_y_subdisplacement = 0;
  extra_samus_y_displacement = 0;
  *(unaligned_uint16 *)((uint8*)&extra_samus_y_subdisplacement  + 1) = g_word_84B48B[j >> 1];
  autojump_timer = 0;
}

uint8 PlmSetup_B71F_SubmergingQuicksand(uint16 j) {  // 0x84B497
  autojump_timer = 0;
  extra_samus_y_subdisplacement = 0x2000;
  extra_samus_y_displacement = 1;
  return 0;
}

uint8 PlmSetup_B723_SandfallsSlow(uint16 j) {  // 0x84B4A8
  extra_samus_y_subdisplacement = 0x4000;
  extra_samus_y_displacement = 1;
  return 0;
}

uint8 PlmSetup_B727_SandFallsFast(uint16 j) {  // 0x84B4B6
  extra_samus_y_subdisplacement = -16384;
  extra_samus_y_displacement = 1;
  return 0;
}

uint8 PlmSetup_QuicksandSurfaceB(uint16 j) {
  if ((samus_collision_direction & 2) == 0)
    return 0;

  if (cur_coll_amt32 == NULL) {
    printf("ERROR: PlmSetup_QuicksandSurfaceB is broken!!\n");
    Unreachable();
    return 0;
  }

  switch (samus_y_dir & 3) {
  case 0:
  case 3:
    if ((samus_collision_direction & 0xF) == 3) {
      if (samus_contact_damage_index == 1) {
        *cur_coll_amt32 = 0;
        return 1;
      } else {
        if ((uint16)(*cur_coll_amt32 >> 8) > 0x30)
          *cur_coll_amt32 = (*cur_coll_amt32 & 0xff0000ff) | 0x3000;// R19_ = 0x30;
        flag_samus_in_quicksand++;
      }
    }
    break;
  case 2:
    if (samus_contact_damage_index == 1) {
      *cur_coll_amt32 = 0;
      return 1;
    } else {
      flag_samus_in_quicksand++;
      return 0;
    }
  }
  return 0;
}

uint8 PlmSetup_B737_SubmergingQuicksand(uint16 j) {  // 0x84B541
  samus_y_subspeed = 0;
  samus_y_speed = 0;
  samus_y_subaccel = 0;
  samus_y_accel = 0;
  return 0;
}

uint8 PlmSetup_B73B_B73F_SandFalls(uint16 j) {  // 0x84B54F
  return 0;
}

uint8 PlmSetup_ClearShitroidInvisibleWall(uint16 j) {  // 0x84B551
  int16 v2;

  uint16 v1 = plm_block_indices[j >> 1];
  v2 = 10;
  do {
    level_data[v1 >> 1] &= 0xFFF;
    v1 += room_width_in_blocks * 2;
    --v2;
  } while (v2);
  return 0;
}

uint8 PlmSetup_B767_ClearShitroidInvisibleWall(uint16 j) {  // 0x84B56F
  int16 v2;

  uint16 v1 = plm_block_indices[j >> 1];
  v2 = 10;
  do {
    level_data[v1 >> 1] = level_data[v1 >> 1] & 0xFFF | 0x8000;
    v1 += room_width_in_blocks * 2;
    --v2;
  } while (v2);
  return 0;
}

uint8 PlmSetup_B76B_SaveStationTrigger(uint16 j) {  // 0x84B590
  if (!power_bomb_explosion_status
      && (samus_pose == kPose_01_FaceR_Normal || samus_pose == kPose_02_FaceL_Normal)
      && !save_station_lockout_flag
      && (samus_collision_direction & 0xF) == 3) {
    CalculatePlmBlockCoords(j);
    if ((uint16)(samus_x_pos - 8) >> 4 == plm_x_block) {
      int v1 = j >> 1;
      uint16 v2 = plm_block_indices[v1];
      plm_block_indices[v1] = 0;
      plm_header_ptr[v1] = 0;
      uint16 v3 = 78;
      while (v2 != plm_block_indices[v3 >> 1]) {
        v3 -= 2;
        if ((v3 & 0x8000) != 0)
          return 1;
      }
      int v4 = v3 >> 1;
      ++plm_instr_list_ptrs[v4];
      ++plm_instr_list_ptrs[v4];
      plm_instruction_timer[v4] = 1;
    }
  }
  return 1;
}

uint8 PlmSetup_B76F_SaveStation(uint16 j) {  // 0x84B5EE
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xB04D);
  return 0;
}

uint8 PlmSetup_MotherBrainRoomEscapeDoor(uint16 j) {  // 0x84B5F8
  uint16 v1 = plm_block_indices[j >> 1];
  WriteLevelDataBlockTypeAndBts(v1, 0x9001);
  uint16 v2 = room_width_in_blocks * 2 + v1;
  WriteLevelDataBlockTypeAndBts(v2, 0xD0FF);
  uint16 v3 = room_width_in_blocks * 2 + v2;
  WriteLevelDataBlockTypeAndBts(v3, 0xD0FF);
  WriteLevelDataBlockTypeAndBts(
    room_width_in_blocks * 2 + v3,
    0xD0FF);
  return 0;
}

uint8 PlmSetup_B7EB_EnableSoundsIn32Frames(uint16 j) {  // 0x84B7C3
  uint16 v1;
  if (area_index == 6)
    v1 = 32;
  else
    v1 = 240;
  int v2 = j >> 1;
  plm_timers[v2] = v1;
  plm_pre_instrs[v2] = FUNC16(PlmPreInstr_B7EB_DecTimerEnableSoundsDeletePlm);
  return 0;
}

void PlmPreInstr_B7EB_DecTimerEnableSoundsDeletePlm(uint16 k) {  // 0x84B7DD
  int v2 = k >> 1;
  if (plm_timers[v2]-- == 1) {
    debug_disable_sounds = 0;
    plm_header_ptr[v2] = 0;
  }
}

void PlmPreInstr_WakeAndLavaIfBoosterCollected(uint16 k) {  // 0x84B7EF
  if ((collected_items & 0x2000) != 0) {
    if ((fx_target_y_pos & 0x8000) != 0) {
      plm_header_ptr[k >> 1] = 0;
    } else {
      fx_y_vel = -128;
      int v1 = k >> 1;
      plm_instruction_timer[v1] = 1;
      ++plm_instr_list_ptrs[v1];
      ++plm_instr_list_ptrs[v1];
      plm_timers[v1] = 0;
    }
  } else {
    fx_target_y_pos = -1;
    fx_y_vel = 0;
    fx_timer = 0;
    earthquake_timer = 0;
    plm_header_ptr[k >> 1] = 0;
  }
}

void PlmPreInstr_WakePLMAndStartFxMotionSamusFarLeft(uint16 k) {  // 0x84B82A
  if (samus_x_pos <= 0xAE0) {
    fx_timer = 1;
    int v1 = k >> 1;
    plm_instruction_timer[v1] = 1;
    ++plm_instr_list_ptrs[v1];
    ++plm_instr_list_ptrs[v1];
    plm_timers[v1] = 0;
  }
}

void PlmPreInstr_AdvanceLavaSamusMovesLeft(uint16 k) {  // 0x84B846
  static const uint16 g_word_84B876[10] = {
     0x72b,  0x1bf,
    0xff50,  0x50a,
     0x167, 0xff20,
     0x244,  0x100,
    0xff20, 0x8000,
  };


  int v1 = k >> 1;
  uint16 v2 = plm_timers[v1];
  int v3 = v2 >> 1;
  uint16 v4 = g_word_84B876[v3];
  if ((v4 & 0x8000) != 0) {
    SetEventHappened(0x15);
  } else if (v4 >= samus_x_pos) {
    if (g_word_84B876[v3 + 1] < fx_base_y_pos)
      fx_base_y_pos = g_word_84B876[v3 + 1];
    fx_y_vel = g_word_84B876[v3 + 2];
    plm_timers[v1] = v2 + 6;
  }
}

uint8 PlmSetup_SpeedBoosterEscape(uint16 j) {  // 0x84B89C
  if (CheckEventHappened(0x15))
    plm_header_ptr[j >> 1] = 0;
  return 0;
}

void PlmPreInstr_ShaktoolsRoom(uint16 k) {  // 0x84B8B0
  if (power_bomb_explosion_status) {
    *(unaligned_uint16 *)scrolls = 257;
    *(unaligned_uint16 *)&scrolls[2] = 257;
  }
  if (samus_x_pos > 0x348) {
    SetEventHappened(0xD);
    plm_header_ptr[k >> 1] = 0;
  }
}

uint8 PlmSetup_ShaktoolsRoom(uint16 j) {  // 0x84B8DC
  *(unaligned_uint16 *)scrolls = 1;
  *(unaligned_uint16 *)&scrolls[2] = 0;
  return 0;
}

uint8 WakePlmIfSamusIsBelowAndRightOfTarget(uint16 k, uint16 x_r18, uint16 y_r20) {  // 0x84B8FD
  if (x_r18 < samus_x_pos && y_r20 < samus_y_pos) {
    int v2 = k >> 1;
    plm_instr_list_ptrs[v2] += 2;
    plm_instruction_timer[v2] = 1;
    return false;
  }
  return true;
}

void PlmPreInstr_OldTourianEscapeShaftEscape(uint16 k) {  // 0x84B927
  if (!WakePlmIfSamusIsBelowAndRightOfTarget(k, 240, 2080))
    SpawnEprojWithRoomGfx(0xB4B1, 0);
}

void PlmPreInstr_EscapeRoomBeforeOldTourianEscapeShaft(uint16 k) {  // 0x84B948
  if (!WakePlmIfSamusIsBelowAndRightOfTarget(k, 240, 1344)) {
    fx_y_vel = -104;
    fx_timer = 16;
  }
}

uint8 PlmSetup_B974(uint16 j) {  // 0x84B96C
  // Implemented in BlockReact_ShootableAir
  return 0;
}

uint8 PlmSetup_B9C1_CrittersEscapeBlock(uint16 j) {  // 0x84B978
  if (projectile_type[projectile_index >> 1]) {
    int v1 = j >> 1;
    int v2 = plm_block_indices[v1] >> 1;
    uint16 v3 = level_data[v2] & 0xF000 | 0x9F;
    plm_variable[v1] = v3;
    level_data[v2] = v3 & 0x8FFF;
  } else {
    plm_header_ptr[j >> 1] = 0;
  }
  return 0;
}

const uint8 *PlmInstr_SetCrittersEscapedEvent(const uint8 *plmp, uint16 k) {  // 0x84B9B9
  SetEventHappened(0xF);
  return plmp;
}

uint8 PlmSetup_B9ED_CrittersEscapeBlock(uint16 j) {  // 0x84B9C5
  uint16 v1 = plm_block_indices[j >> 1];
  WriteLevelDataBlockTypeAndBts(v1, 0xC04F);
  uint16 v2 = v1 + room_width_in_blocks * 2;
  WriteLevelDataBlockTypeAndBts(v2, 0xD0FF);
  WriteLevelDataBlockTypeAndBts(v2 + room_width_in_blocks * 2, 0xD0FF);
  return 0;
}

uint8 sub_84B9F1(uint16 j) {  // 0x84B9F1
  uint16 v1 = plm_block_indices[j >> 1];
  level_data[v1 >> 1] = level_data[v1 >> 1] & 0xFFF | 0x8000;
  uint16 v2 = room_width_in_blocks * 2 + v1;
  level_data[v2 >> 1] = level_data[v2 >> 1] & 0xFFF | 0x8000;
  uint16 v3 = room_width_in_blocks + room_width_in_blocks + v2;
  level_data[v3 >> 1] = level_data[v3 >> 1] & 0xFFF | 0x8000;
  int v4 = (uint16)(room_width_in_blocks * 2 + v3) >> 1;
  level_data[v4] = level_data[v4] & 0xFFF | 0x8000;
  return 0;
}

const uint8 *PlmInstr_JumpIfSamusHasNoBombs(const uint8 *plmp, uint16 k) {  // 0x84BA6F
  if ((collected_items & 0x1000) != 0)
    return plmp + 2;
  else
    return INSTRB_RETURN_ADDR(GET_WORD(plmp));
}

uint8 PlmSetup_BB30_CrateriaMainstreetEscape(uint16 j) {  // 0x84BB09
  if (!CheckEventHappened(0xF))
    plm_header_ptr[j >> 1] = 0;
  return 0;
}

const uint8 *PlmInstr_MovePlmRight4Blocks(const uint8 *plmp, uint16 k) {  // 0x84BB25
  plm_block_indices[k >> 1] += 8;
  return plmp;
}

void PlmPreInstr_WakePlmIfTriggered(uint16 k) {  // 0x84BB52
  int v1 = k >> 1;
  if (plm_timers[v1]) {
    ++plm_instr_list_ptrs[v1];
    ++plm_instr_list_ptrs[v1];
    plm_instruction_timer[v1] = 1;
    plm_pre_instrs[v1] = addr_locret_84BB6A;
  }
}

void PlmPreInstr_WakePlmIfTriggeredOrSamusBelowPlm(uint16 k) {  // 0x84BB6B
  CalculatePlmBlockCoords(k);
  if (samus_x_pos >> 4 == plm_x_block && (uint16)((samus_y_pos >> 4) - plm_y_block) < 5
      || plm_timers[k >> 1]) {
    int v1 = k >> 1;
    ++plm_instr_list_ptrs[v1];
    ++plm_instr_list_ptrs[v1];
    plm_instruction_timer[v1] = 1;
    plm_pre_instrs[v1] = FUNC16(PlmPreInstr_Empty5);
  }
}

void PlmPreInstr_WakePlmIfTriggeredOrSamusAbovePlm(uint16 k) {  // 0x84BBA4
  CalculatePlmBlockCoords(k);
  if (samus_x_pos >> 4 == plm_x_block && (uint16)((samus_y_pos >> 4) - plm_y_block) >= 0xFFFC
      || plm_timers[k >> 1]) {
    int v1 = k >> 1;
    ++plm_instr_list_ptrs[v1];
    ++plm_instr_list_ptrs[v1];
    plm_instruction_timer[v1] = 1;
    plm_pre_instrs[v1] = addr_locret_84BBDC;
  }
}

const uint8 *PlmInstr_ClearTrigger(const uint8 *plmp, uint16 k) {  // 0x84BBDD
  plm_timers[k >> 1] = 0;
  return plmp;
}

const uint8 *PlmInstr_SpawnEproj(const uint8 *plmp, uint16 k) {  // 0x84BBE1
  SpawnEprojWithRoomGfx(GET_WORD(plmp), 0);
  return plmp + 2;
}

const uint8 *PlmInstr_WakeEprojAtPlmPos(const uint8 *plmp, uint16 k) {  // 0x84BBF0
  int i;

  uint16 v2 = plm_block_indices[k >> 1];
  for (i = 34; i >= 0; i -= 2) {
    if (v2 == eproj_E[i >> 1])
      break;
  }
  int v4 = i >> 1;
  eproj_instr_timers[v4] = 1;
  eproj_instr_list_ptr[v4] += 2;
  return plmp + 2;
}

void PlmPreInstr_GoToLinkInstrIfShot(uint16 k) {  // 0x84BD0F
  int v2 = k >> 1;
  if (plm_timers[v2]) {
    plm_timers[v2] = 0;
    plm_instr_list_ptrs[v2] = plm_instruction_list_link_reg[v2];
    plm_instruction_timer[v2] = 1;
  }
}

void PlmPreInstr_GoToLinkInstrIfShotWithPowerBomb(uint16 k) {  // 0x84BD26
  int v2 = k >> 1;
  uint16 v3 = plm_timers[v2];
  if (v3) {
    if ((v3 & 0xF00) == 768) {
      plm_timers[v2] = 0;
      plm_instr_list_ptrs[v2] = plm_instruction_list_link_reg[v2];
      plm_instruction_timer[v2] = 1;
      return;
    }
    QueueSfx2_Max6(0x57);
  }
  plm_timers[v2] = 0;
}

void PlmPreInstr_GoToLinkInstrIfShotWithAnyMissile(uint16 k) {  // 0x84BD50
  int16 v3;

  uint16 v2 = plm_timers[k >> 1];
  if (v2) {
    v3 = v2 & 0xF00;
    if (v3 == 512) {
      plm_variables[k >> 1] = 119;
      goto LABEL_4;
    }
    if (v3 == 256) {
LABEL_4:;
      int v4 = k >> 1;
      plm_timers[v4] = 0;
      plm_instr_list_ptrs[v4] = plm_instruction_list_link_reg[v4];
      plm_instruction_timer[v4] = 1;
      return;
    }
    QueueSfx2_Max6(0x57);
  }
  plm_timers[k >> 1] = 0;
}

void PlmPreInstr_GoToLinkInstrIfShotWithSuperMissile(uint16 k) {  // 0x84BD88
  int v2 = k >> 1;
  uint16 v3 = plm_timers[v2];
  if (v3) {
    if ((v3 & 0xF00) == 512) {
      plm_timers[v2] = 0;
      plm_instr_list_ptrs[v2] = plm_instruction_list_link_reg[v2];
      plm_instruction_timer[v2] = 1;
      return;
    }
    QueueSfx2_Max6(0x57);
  }
  plm_timers[v2] = 0;
}

void PlmPreInstr_GoToLinkInstruction(uint16 k) {  // 0x84BDB2
  int v2 = k >> 1;
  plm_timers[v2] = 0;
  plm_instr_list_ptrs[v2] = plm_instruction_list_link_reg[v2];
  plm_instruction_timer[v2] = 1;
}

void PlmPreInstr_PlayDudSound(uint16 k) {  // 0x84BE1C
  int v2 = k >> 1;
  if (plm_timers[v2])
    QueueSfx2_Max6(0x57);
  plm_timers[v2] = 0;
}

void PlmPreInstr_GotoLinkIfBoss1Dead(uint16 k) {  // 0x84BDD4
  if (CheckBossBitForCurArea(1) & 1)
    PlmPreInstr_GoToLinkInstruction(k);
  else
    PlmPreInstr_PlayDudSound(k);
}

void PlmPreInstr_GotoLinkIfMiniBossDead(uint16 k) {  // 0x84BDE3
  if (CheckBossBitForCurArea(2) & 1)
    PlmPreInstr_GoToLinkInstruction(k);
  else
    PlmPreInstr_PlayDudSound(k);
}

void PlmPreInstr_GotoLinkIfTorizoDead(uint16 k) {  // 0x84BDF2
  if (CheckBossBitForCurArea(4) & 1)
    PlmPreInstr_GoToLinkInstruction(k);
  else
    PlmPreInstr_PlayDudSound(k);
}

void PlmPreInstr_GotoLinkIfEnemyDeathQuotaOk(uint16 k) {  // 0x84BE01
  if (num_enemies_killed_in_room < num_enemy_deaths_left_to_clear) {
    PlmPreInstr_PlayDudSound(k);
  } else {
    SetEventHappened(0);
    PlmPreInstr_GoToLinkInstruction(k);
  }
}

void PlmPreInstr_GotoLinkIfTourianStatueFinishedProcessing(uint16 k) {  // 0x84BE1F
  if ((tourian_entrance_statue_finished & 0x8000) == 0)
    PlmPreInstr_PlayDudSound(k);
  else
    PlmPreInstr_GoToLinkInstruction(k);
}

void PlmPreInstr_GotoLinkIfCrittersEscaped(uint16 k) {  // 0x84BE30
  if (CheckEventHappened(0xF) & 1)
    PlmPreInstr_GoToLinkInstruction(k);
  else
    PlmPreInstr_PlayDudSound(k);
}

const uint8 *PlmInstr_SetGreyDoorPreInstr(const uint8 *plmp, uint16 k) {  // 0x84BE3F
  plm_pre_instrs[k >> 1] = kGrayDoorPreInstrs[plm_variable[k >> 1] >> 1];
  return plmp;
}

uint8 PlmSetup_C806_LeftGreenGateTrigger(uint16 j) {  // 0x84C54D
  if ((projectile_type[projectile_index >> 1] & 0xFFF) == 512)
    return sub_84C63F(j);
  QueueSfx2_Max6(0x57);
  plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_C80A_RightGreenGateTrigger(uint16 j) {  // 0x84C56C
  if ((projectile_type[projectile_index >> 1] & 0xFFF) == 512)
    return sub_84C647(j);
  QueueSfx2_Max6(0x57);
  plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_C80E_LeftRedGateTrigger(uint16 j) {  // 0x84C58B
  int16 v1;

  v1 = projectile_type[projectile_index >> 1] & 0xFFF;
  if (v1 == 256 || v1 == 512)
    return sub_84C63F(j);
  QueueSfx2_Max6(0x57);
  plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_C812_RightRedGateTrigger(uint16 j) {  // 0x84C5AF
  int16 v1;

  v1 = projectile_type[projectile_index >> 1] & 0xFFF;
  if (v1 == 256 || v1 == 512)
    return sub_84C647(j);
  QueueSfx2_Max6(0x57);
  plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_C822_RightYellowGateTrigger(uint16 j) {  // 0x84C5F1
  if ((projectile_type[projectile_index >> 1] & 0xFFF) != 768)
    return sub_84C647(j);
  QueueSfx2_Max6(0x57);
  plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_C81E_LeftYellowGateTrigger(uint16 j) {  // 0x84C5D3
  if ((projectile_type[projectile_index >> 1] & 0xFFF) == 768)
    return sub_84C63F(j);
  QueueSfx2_Max6(0x57);
  int v1 = j >> 1;
  plm_header_ptr[v1] = 0;
  return PlmSetup_C822_RightYellowGateTrigger(j);
}

uint8 PlmSetup_C81A_RightBlueGateTrigger(uint16 j) {  // 0x84C627
  if ((projectile_type[projectile_index >> 1] & 0xFFF) != 768)
    return sub_84C647(j);
  plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_C816_LeftBlueGateTrigger(uint16 j) {  // 0x84C610
  if ((projectile_type[projectile_index >> 1] & 0xFFF) != 768)
    return sub_84C63F(j);
  plm_header_ptr[j >> 1] = 0;
  return PlmSetup_C81A_RightBlueGateTrigger(j);
}

uint8 sub_84C63F(uint16 j) {  // 0x84C63F
  return sub_84C64C(j, plm_block_indices[j >> 1] + 2);
}

uint8 sub_84C647(uint16 j) {  // 0x84C647
  return sub_84C64C(j, plm_block_indices[j >> 1] - 2);
}

uint8 sub_84C64C(uint16 j, uint16 a) {  // 0x84C64C
  uint16 v2 = 78;
  while (a != plm_block_indices[v2 >> 1]) {
    v2 -= 2;
    if ((v2 & 0x8000) != 0)
      goto LABEL_7;
  }
  int v3;
  v3 = v2 >> 1;
  if (!plm_timers[v3])
    ++plm_timers[v3];
LABEL_7:
  plm_header_ptr[j >> 1] = 0;
  return 1;
}

void SetBts0x10FiveStepsDown(uint16 j) {  // 0x84C66A
  uint16 v1 = SetBtsTo0x10AdvanceRow(plm_block_indices[j >> 1] >> 1);
  uint16 v2 = SetBtsTo0x10AdvanceRow(v1);
  uint16 v3 = SetBtsTo0x10AdvanceRow(v2);
  uint16 v4 = SetBtsTo0x10AdvanceRow(v3);
  SetBtsTo0x10AdvanceRow(v4);
}

uint16 SetBtsTo0x10AdvanceRow(uint16 k) {  // 0x84C67F
  *(unaligned_uint16 *)&BTS[k] = (BTS[k + 1] << 8) | 0x10;
  return room_width_in_blocks + k;
}

void SetBts0x10FiveStepsUp(uint16 j) {  // 0x84C694
  uint16 v1 = SetBtsTo0x10AdvanceRowUp(plm_block_indices[j >> 1] >> 1);
  uint16 v2 = SetBtsTo0x10AdvanceRowUp(v1);
  uint16 v3 = SetBtsTo0x10AdvanceRowUp(v2);
  uint16 v4 = SetBtsTo0x10AdvanceRowUp(v3);
  SetBtsTo0x10AdvanceRowUp(v4);
}

uint16 SetBtsTo0x10AdvanceRowUp(uint16 k) {  // 0x84C6A9
  *(unaligned_uint16 *)&BTS[k] = (BTS[k + 1] << 8) | 0x10;
  return k - room_width_in_blocks;
}

uint8 PlmSetup_C82A_DownwardsClosedGate(uint16 j) {  // 0x84C6BE
  SpawnEprojWithRoomGfx(0xE659, 0);
  SetBts0x10FiveStepsDown(j);
  return 0;
}

uint8 PlmSetup_C832_UpwardsClosedGate(uint16 j) {  // 0x84C6CB
  SpawnEprojWithRoomGfx(0xE675, 0);
  SetBts0x10FiveStepsUp(j);
  return 0;
}

uint8 PlmSetup_C826_DownwardsOpenGate(uint16 j) {  // 0x84C6D8
  SetBts0x10FiveStepsDown(j);
  return 0;
}

uint8 PlmSetup_C82E_UpwardsOpenGate(uint16 j) {  // 0x84C6DC
  SetBts0x10FiveStepsUp(j);
  return 0;
}

uint8 PlmSetup_C836_DownwardsGateShootblock(uint16 j) {  // 0x84C6E0
  int v1 = j >> 1;
  plm_instr_list_ptrs[v1] = kDowardGatePlmListPtrs[plm_room_arguments[v1] >> 1];
  uint16 v2 = kDowardGateLeftBlockBts[plm_room_arguments[v1] >> 1];
  if (v2)
    WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] - 2, v2);
  uint16 v3 = kDowardGateRightBlockBts[plm_room_arguments[v1] >> 1];
  if (v3)
    WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] + 2, v3);
  return 0;
}

uint8 PlmSetup_C73A_UpwardsGateShootblock(uint16 j) {  // 0x84C73A
  int v1 = j >> 1;
  plm_instr_list_ptrs[v1] = kUpwardGatePlmListPtrs[plm_room_arguments[v1] >> 1];
  uint16 v2 = kUpwardGateLeftBlockBts[plm_room_arguments[v1] >> 1];
  if (v2)
    WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] - 2, v2);
  uint16 v3 = kUpwardGateRightBlockBts[plm_room_arguments[v1] >> 1];
  if (v3)
    WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] + 2, v3);
  return 0;
}

uint8 PlmSetup_C794_GreyDoor(uint16 j) {  // 0x84C794
  int v1 = j >> 1;
  plm_variable[v1] = (uint16)(HIBYTE(plm_room_arguments[v1]) & 0x7C) >> 1;
  plm_room_arguments[v1] &= ~0x7C00;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1], 0xC044);
  return 0;
}

uint8 PlmSetup_Door_Colored(uint16 j) {  // 0x84C7B1
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xC044);
  return 0;
}

uint8 PlmSetup_Door_Blue(uint16 j) {  // 0x84C7BB
//  if (sign16(projectile_index))
//    printf("BUG: projectile_index invalid\n");
  if (!sign16(projectile_index) && (projectile_type[projectile_index >> 1] & 0xF00) == 768) {
    plm_header_ptr[j >> 1] = 0;
  } else {
    uint16 v1 = plm_block_indices[j >> 1];
    level_data[v1 >> 1] = level_data[v1 >> 1] & 0xFFF | 0x8000;
  }
  return 0;
}

uint8 PlmSetup_Door_Strange(uint16 j) {  // 0x84C7E2
  int v1 = j >> 1;
  uint16 v2 = plm_block_indices[v1];
  plm_block_indices[v1] = 0;
  uint16 v3 = 78;
  while (v2 != plm_block_indices[v3 >> 1]) {
    v3 -= 2;
    if ((v3 & 0x8000) != 0)
      return 0;
  }
  plm_timers[v3 >> 1] = projectile_type[(int16)projectile_index >> 1] & 0x1FFF | 0x8000;
  return 0;
}

const uint8 *PlmInstr_SetBtsTo1(const uint8 *plmp, uint16 k) {  // 0x84CD93
  BTS[plm_block_indices[k >> 1] >> 1] = 1;
  return plmp;
}

uint8 PlmSetup_D028_D02C_Unused(uint16 j) {  // 0x84CDC2
  if (samus_pose == kPose_81_FaceR_Screwattack || samus_pose == kPose_82_FaceL_Screwattack) {
    int v1 = j >> 1;
    int v2 = plm_block_indices[v1] >> 1;
    uint16 v3 = level_data[v2];
    plm_variable[v1] = v3;
    level_data[v2] = v3 & 0xFFF;
    return 0;
  } else {
    plm_header_ptr[j >> 1] = 0;
    return 1;
  }
}

uint8 PlmSetup_RespawningSpeedBoostBlock(uint16 j) {  // 0x84CDEA
  if ((speed_boost_counter & 0xF00) == 1024
      || samus_pose == kPose_C9_FaceR_Shinespark_Horiz
      || samus_pose == kPose_CA_FaceL_Shinespark_Horiz
      || samus_pose == kPose_CB_FaceR_Shinespark_Vert
      || samus_pose == kPose_CC_FaceL_Shinespark_Vert
      || samus_pose == kPose_CD_FaceR_Shinespark_Diag
      || samus_pose == kPose_CE_FaceL_Shinespark_Diag) {
    int v1 = j >> 1;
    int v2 = plm_block_indices[v1] >> 1;
    uint16 v3 = level_data[v2] & 0xF000 | 0xB6;
    plm_variable[v1] = v3;
    level_data[v2] = v3 & 0xFFF;
    return 0;
  } else {
    plm_header_ptr[j >> 1] = 0;
    return 1;
  }
}

uint8 PlmSetup_RespawningCrumbleBlock(uint16 j) {  // 0x84CE37
  if ((samus_collision_direction & 0xF) == 3) {
    int v1 = j >> 1;
    int v2 = plm_block_indices[v1] >> 1;
    uint16 v3 = level_data[v2] & 0xF000 | 0xBC;
    plm_variable[v1] = v3;
    level_data[v2] = v3 & 0x8FFF;
    plm_instruction_timer[v1] = 4;
  } else {
    plm_header_ptr[j >> 1] = 0;
  }
  return 1;
}

uint8 PlmSetup_RespawningShotBlock(uint16 j) {  // 0x84CE6B
  int v1 = j >> 1;
  int v2 = plm_block_indices[v1] >> 1;
  uint16 v3 = level_data[v2] & 0xF000 | 0x52;
  plm_variable[v1] = v3;
  level_data[v2] = v3 & 0x8FFF;
  return 0;
}

uint8 PlmSetup_RespawningBombBlock(uint16 j) {  // 0x84CE83
if (samus_contact_damage_index >= 1 &&
    samus_contact_damage_index <= 3) {
    int v2 = j >> 1;
    int v3 = plm_block_indices[v2] >> 1;
    uint16 v4 = level_data[v3] & 0xF000 | 0x58;
    plm_variable[v2] = v4;
    level_data[v3] = v4 & 0xFFF;
    return 0;
  } else {
    plm_header_ptr[j >> 1] = 0;
    return 1;
  }
}

uint8 PlmSetup_RespawningBombBlock2(uint16 j) {  // 0x84CEDA
  int16 v1;

  v1 = projectile_type[projectile_index >> 1] & 0xF00;
  if (v1 == 1280) {
    int v5 = j >> 1;
    plm_instr_list_ptrs[v5] += 3;
    int v6 = plm_block_indices[v5] >> 1;
    uint16 v7 = level_data[v6] & 0xF000 | 0x58;
    plm_variable[v5] = v7;
    level_data[v6] = v7 & 0x8FFF;
  } else if (v1 == 768) {
    int v2 = j >> 1;
    int v3 = plm_block_indices[v2] >> 1;
    uint16 v4 = level_data[v3] & 0xF000 | 0x58;
    plm_variable[v2] = v4;
    level_data[v3] = v4 & 0x8FFF;
  } else {
    plm_header_ptr[j >> 1] = 0;
  }
  return 0;
}

uint8 PlmSetup_RespawningPowerBombBlock(uint16 j) {  // 0x84CF2E
  int16 v1;

  v1 = projectile_type[projectile_index >> 1] & 0xF00;
  if (v1 == 1280) {
    plm_instr_list_ptrs[j >> 1] = addr_kPlmInstrList_C91C;
  } else if (v1 == 768) {
    int v2 = j >> 1;
    int v3 = plm_block_indices[v2] >> 1;
    uint16 v4 = level_data[v3] & 0xF000 | 0x57;
    plm_variable[v2] = v4;
    level_data[v3] = v4 & 0x8FFF;
  } else {
    plm_header_ptr[j >> 1] = 0;
  }
  return 0;
}

uint8 PlmSetup_D08C_SuperMissileBlockRespawning(uint16 j) {  // 0x84CF67
  int16 v1;

  v1 = projectile_type[projectile_index >> 1] & 0xF00;
  if (v1 == 1280 || v1 == 768) {
    plm_instr_list_ptrs[j >> 1] = addr_kPlmInstrList_C922;
  } else if (v1 == 512) {
    int v2 = j >> 1;
    int v3 = plm_block_indices[v2] >> 1;
    uint16 v4 = level_data[v3] & 0xF000 | 0x9F;
    plm_variable[v2] = v4;
    level_data[v3] = v4 & 0x8FFF;
  } else {
    plm_header_ptr[j >> 1] = 0;
  }
  return 0;
}

uint8 PlmSetup_D08C_CrumbleBlock(uint16 j) {  // 0x84CFA0
  int16 v1 = projectile_type[projectile_index >> 1] & 0xF00;
  if (v1 != 1280 && v1 != 768)
    plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_D0DC_BreakableGrappleBlock(uint16 j) {  // 0x84CFB5
  int v1 = j >> 1;
  uint16 v2 = plm_block_indices[v1];
  plm_variable[v1] = level_data[v2 >> 1];
  *(unaligned_uint16 *)&BTS[v2 >> 1] = BTS[(v2 >> 1) + 1] << 8;
  return 0x41;
}

uint8 PlmSetup_D0D8_SetVFlag(uint16 j) {  // 0x84CFCD
  return 0x41;
}

uint8 PlmSetup_D0D8_ClearVflag(uint16 j) {  // 0x84CFD1
  return 1;
}

uint8 PlmSetup_D0E8_GiveSamusDamage(uint16 j) {  // 0x84CFD5
  ++samus_periodic_damage;
  return 0x41;
}

uint8 PlmSetup_D113_LowerNorfairChozoRoomPlug(uint16 j) {  // 0x84D108
  uint16 a = 0; // a undefined
  level_data[plm_block_indices[j >> 1] >> 1] = a & 0xFFF;
  return 0;
}

uint8 PlmSetup_D127(uint16 j) {  // 0x84D117
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xC000);
  return 0;
}

uint8 PlmSetup_D138(uint16 j) {  // 0x84D12B
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xE000);
  return 0;
}

const uint8 *PlmInstr_FxBaseYPos_0x2D2(const uint8 *plmp, uint16 k) {  // 0x84D155
  fx_base_y_pos = 722;
  return plmp;
}

void PlmPreInstr_DeletePlmAndSpawnTriggerIfBlockDestroyed(uint16 k) {  // 0x84D15C
  uint16 prod = 8 * (uint8)room_width_in_blocks;
  uint16 v1 = 2 * (prod + 4);
  if (level_data[v1 >> 1] == 255) {
    WriteLevelDataBlockTypeAndBts(v1, 0xB083);
    plm_header_ptr[plm_id >> 1] = 0;
  }
}

uint8 PlmSetup_D6DA_LowerNorfairChozoHandTrigger(uint16 j) {  // 0x84D18F
  if ((collected_items & 0x200) != 0
      && (samus_collision_direction & 0xF) == 3
      && (samus_pose == kPose_1D_FaceR_Morphball_Ground
          || samus_pose == kPose_79_FaceR_Springball_Ground
          || samus_pose == kPose_7A_FaceL_Springball_Ground)) {
    SetEventHappened(0xC);
    enemy_data[0].parameter_1 = 1;
    int v2 = plm_block_indices[j >> 1] >> 1;
    level_data[v2] &= 0xFFF;
    CallSomeSamusCode(0);
    SpawnHardcodedPlm((SpawnHardcodedPlmArgs) { 0x0c, 0x1d, 0xd113 });
  }
  plm_header_ptr[j >> 1] = 0;
  return 1;
}

void PlmPreInstr_IncrementRoomArgIfShotBySuperMissile(uint16 k) {  // 0x84D1E6
  int v1 = k >> 1;
  uint16 v2 = plm_timers[v1];
  if ((v2 & 0xF00) == 512 || (v2 & 0xF00) == 256)
    plm_room_arguments[v1]++;
  plm_timers[v1] = 0;
}

const uint8 *PlmInstr_GotoIfRoomArgLess(const uint8 *plmp, uint16 k) {  // 0x84D2F9
  if (plm_room_arguments[k >> 1] >= GET_WORD(plmp))
    return plmp + 4;
  else
    return INSTRB_RETURN_ADDR(GET_WORD(plmp + 2));
}

const uint8 *PlmInstr_SpawnFourMotherBrainGlass(const uint8 *plmp, uint16 k) {  // 0x84D30B
  QueueSfx3_Max15(0x2E);
  SpawnMotherBrainGlassShatteringShard(GET_WORD(plmp + 0));
  SpawnMotherBrainGlassShatteringShard(GET_WORD(plmp + 2));
  SpawnMotherBrainGlassShatteringShard(GET_WORD(plmp + 4));
  SpawnMotherBrainGlassShatteringShard(GET_WORD(plmp + 6));
  return plmp + 8;
}

void SpawnMotherBrainGlassShatteringShard(uint16 a) {  // 0x84D331
  SpawnEprojWithRoomGfx(0xCEFC, a);
}

void PlmPreInstr_WakePlmIfSamusHasBombs(uint16 k) {  // 0x84D33B
  if ((collected_items & 0x1000) != 0) {
    int v1 = k >> 1;
    plm_instruction_timer[v1] = 1;
    plm_instr_list_ptrs[v1] += 2;
    plm_pre_instrs[v1] = FUNC16(nullsub_351);
  }
}

const uint8 *PlmInstr_SpawnTorizoStatueBreaking(const uint8 *plmp, uint16 k) {  // 0x84D357
  SpawnEprojWithRoomGfx(0xA993, GET_WORD(plmp));
  return plmp + 2;
}

const uint8 *PlmInstr_QueueSong1MusicTrack(const uint8 *plmp, uint16 k) {  // 0x84D3C7
  QueueMusic_Delayed8(6);
  return plmp;
}

const uint8 *PlmInstr_TransferWreckedShipChozoSpikesToSlopes(const uint8 *plmp, uint16 k) {  // 0x84D3D7
  WriteLevelDataBlockTypeAndBts(0x1608, 0x1012);
  WriteLevelDataBlockTypeAndBts(0x160A, 0x1013);
  return plmp;
}

const uint8 *PlmInstr_TransferWreckedShipSlopesToChozoSpikes(const uint8 *plmp, uint16 k) {  // 0x84D3F4
  WriteLevelDataBlockTypeAndBts(0x1608, 0xA000);
  WriteLevelDataBlockTypeAndBts(0x160A, 0xA000);
  return plmp;
}

void PlmPreInstr_WakeOnKeyPress(uint16 k) {  // 0x84D4BF
  if ((joypad1_newkeys & (uint16)(kButton_B | kButton_Y | kButton_Left | kButton_Right | kButton_A | kButton_X)) != 0) {
    int v2 = k >> 1;
    plm_instruction_timer[v2] = 1;
    ++plm_instr_list_ptrs[v2];
    ++plm_instr_list_ptrs[v2];
  }
}

const uint8 *PlmInstr_EnableWaterPhysics(const uint8 *plmp, uint16 k) {  // 0x84D525
  fx_liquid_options &= ~4;
  return plmp;
}

const uint8 *PlmInstr_SpawnN00bTubeCrackEproj(const uint8 *plmp, uint16 k) {  // 0x84D52C
  SpawnEprojWithRoomGfx(0xD904, 0);
  return plmp;
}

const uint8 *PlmInstr_DiagonalEarthquake(const uint8 *plmp, uint16 k) {  // 0x84D536
  earthquake_type = 11;
  earthquake_timer = 64;
  return plmp;
}

const uint8 *PlmInstr_Spawn10shardsAnd6n00bs(const uint8 *plmp, uint16 k) {  // 0x84D543
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 0);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 2);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 4);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 6);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 8);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 0xA);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 0xC);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 0xE);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 0x10);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeShards, 0x12);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeReleasedAirBubbles, 0);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeReleasedAirBubbles, 2);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeReleasedAirBubbles, 4);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeReleasedAirBubbles, 6);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeReleasedAirBubbles, 8);
  SpawnEprojWithRoomGfx(addr_kEproj_N00bTubeReleasedAirBubbles, 0xA);
  return plmp;
}

const uint8 *PlmInstr_DisableSamusControls(const uint8 *plmp, uint16 k) {  // 0x84D5E6
  CallSomeSamusCode(0);
  return plmp;
}

const uint8 *PlmInstr_EnableSamusControls(const uint8 *plmp, uint16 k) {  // 0x84D5EE
  CallSomeSamusCode(1);
  return plmp;
}

uint8 PlmSetup_MotherBrainGlass(uint16 j) {  // 0x84D5F6
  int v1 = j >> 1;
  plm_room_arguments[v1] = 0;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1], 0x8044);
  return 0;
}

uint8 PlmSetup_DeletePlmIfAreaTorizoDead(uint16 j) {  // 0x84D606
  if (CheckBossBitForCurArea(4) & 1)
    plm_header_ptr[j >> 1] = 0;
  return 0;
}

uint8 PlmSetup_MakeBllockChozoHandTrigger(uint16 j) {  // 0x84D616
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xB080);
  return 0;
}

uint8 PlmSetup_D6F2_WreckedShipChozoHandTrigger(uint16 j) {  // 0x84D620
  if (CheckBossBitForCurArea(1) & 1
      && (samus_collision_direction & 0xF) == 3
      && (samus_pose == kPose_1D_FaceR_Morphball_Ground
          || samus_pose == kPose_79_FaceR_Springball_Ground
          || samus_pose == kPose_7A_FaceL_Springball_Ground)) {
    enemy_data[0].parameter_1 = 1;
    *(unaligned_uint16 *)&scrolls[7] = 514;
    *(unaligned_uint16 *)&scrolls[13] = 257;
    int v1 = plm_block_indices[j >> 1] >> 1;
    level_data[v1] &= 0xFFF;
    CallSomeSamusCode(0);
    SpawnHardcodedPlm((SpawnHardcodedPlmArgs) { 0x17, 0x1d, 0xd6f8 });
  }
  plm_header_ptr[j >> 1] = 0;
  return 1;
}

uint8 PlmSetup_D700_MakePlmAirBlock_Unused(uint16 j) {  // 0x84D67F
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0x44);
  return 0;
}

uint8 PlmSetup_D704_AlteranateLowerNorfairChozoHand_Unused(uint16 j) {  // 0x84D689
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0x8044);
  return 0;
}

uint8 PlmSetup_D708_LowerNorfairChozoBlockUnused(uint16 j) {  // 0x84D693
  int v1 = j >> 1;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1], 0x8044);
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1] + 2, 0x50FF);
  WriteLevelDataBlockTypeAndBts(
    room_width_in_blocks
    + room_width_in_blocks
    + plm_block_indices[v1],
    0xD0FF);
  WriteLevelDataBlockTypeAndBts(
    room_width_in_blocks
    + room_width_in_blocks
    + plm_block_indices[v1]
    + 2,
    0xD0FF);
  return 0;
}

uint8 PlmSetup_D70C_NoobTube(uint16 j) {  // 0x84D6CC
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0x8044);
  return 0;
}

void PlmPreInstr_WakePlmIfRoomArgumentDoorIsSet(uint16 k) {  // 0x84D753
  int v2 = k >> 1;
  int idx = PrepareBitAccess(plm_room_arguments[v2]);
  if ((bitmask & opened_door_bit_array[idx]) != 0) {
    int v3 = k >> 1;
    plm_pre_instrs[v3] = addr_locret_84D779;
    plm_instr_list_ptrs[v3] = plm_instruction_list_link_reg[v3];
    plm_instruction_timer[v3] = 1;
  }
}

const uint8 *PlmInstr_ShootEyeDoorProjectileWithProjectileArg(const uint8 *plmp, uint16 k) {  // 0x84D77A
  SpawnEprojWithRoomGfx(addr_kEproj_EyeDoorProjectile, GET_WORD(plmp));
  QueueSfx2_Max6(0x4C);
  return plmp + 2;
}

const uint8 *PlmInstr_SpawnEyeDoorSweatEproj(const uint8 *plmp, uint16 k) {  // 0x84D790
  SpawnEprojWithRoomGfx(addr_kEproj_EyeDoorSweat, GET_WORD(plmp));
  return plmp + 2;
}

const uint8 *PlmInstr_SpawnTwoEyeDoorSmoke(const uint8 *plmp, uint16 k) {  // 0x84D79F
  SpawnEprojWithRoomGfx(0xE517, 0x30A);
  SpawnEprojWithRoomGfx(0xE517, 0x30A);
  return plmp;
}

const uint8 *PlmInstr_SpawnEyeDoorSmokeProjectile(const uint8 *plmp, uint16 k) {  // 0x84D7B6
  SpawnEprojWithRoomGfx(addr_kEproj_EyeDoorSmoke, 0xB);
  return plmp;
}

const uint8 *PlmInstr_MoveUpAndMakeBlueDoorFacingRight(const uint8 *plmp, uint16 k) {  // 0x84D7C3
  int v2 = k >> 1;
  uint16 blk = (plm_block_indices[v2] -= room_width_in_blocks * 2);
  WriteLevelDataBlockTypeAndBts(blk, 0xC041);
  sub_84D7EF(blk);
  return plmp;
}

const uint8 *PlmInstr_MoveUpAndMakeBlueDoorFacingLeft(const uint8 *plmp, uint16 k) {  // 0x84D7DA
  int v2 = k >> 1;
  uint16 blk = (plm_block_indices[v2] -= room_width_in_blocks * 2);
  WriteLevelDataBlockTypeAndBts(blk, 0xC040);
  sub_84D7EF(blk);
  return plmp;
}

void sub_84D7EF(uint16 k) {  // 0x84D7EF
  uint16 v1 = room_width_in_blocks * 2 + k;
  WriteLevelDataBlockTypeAndBts(v1, 0xD0FF);
  uint16 v2 = room_width_in_blocks * 2 + v1;
  WriteLevelDataBlockTypeAndBts(v2, 0xD0FE);
  WriteLevelDataBlockTypeAndBts(room_width_in_blocks * 2 + v2, 0xD0FD);
}

uint8 PlmSetup_EyeDoorEye(uint16 j) {  // 0x84DA8C
  int idx = PrepareBitAccess(plm_room_arguments[j >> 1]);
  if ((bitmask & opened_door_bit_array[idx]) == 0) {
    int v1 = j >> 1;
    WriteLevelDataBlockTypeAndBts(plm_block_indices[v1], 0xC044);
    WriteLevelDataBlockTypeAndBts(2 * room_width_in_blocks + plm_block_indices[v1], 0xD0FF);
  }
  return 0;
}

uint8 PlmSetup_EyeDoor(uint16 j) {  // 0x84DAB9
  int idx = PrepareBitAccess(plm_room_arguments[j >> 1]);
  if ((bitmask & opened_door_bit_array[idx]) == 0)
    WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0xA000);
  return 0;
}

void PlmPreInstr_SetMetroidsClearState_Ev0x10(uint16 k) {  // 0x84DADE
  if (num_enemies_killed_in_room >= num_enemy_deaths_left_to_clear)
    SetEventHappened(0x10);
}

void PlmPreInstr_SetMetroidsClearState_Ev0x11(uint16 k) {  // 0x84DAEE
  if (num_enemies_killed_in_room >= num_enemy_deaths_left_to_clear)
    SetEventHappened(0x11);
}

void PlmPreInstr_SetMetroidsClearState_Ev0x12(uint16 k) {  // 0x84DAFE
  if (num_enemies_killed_in_room >= num_enemy_deaths_left_to_clear)
    SetEventHappened(0x12);
}

void PlmPreInstr_SetMetroidsClearState_Ev0x13(uint16 k) {  // 0x84DB0E
  if (num_enemies_killed_in_room >= num_enemy_deaths_left_to_clear)
    SetEventHappened(0x13);
}

uint8 PlmSetup_SetMetroidRequiredClearState(uint16 j) {  // 0x84DB1E
  plm_pre_instrs[j >> 1] = off_84DB28[plm_room_arguments[j >> 1] >> 1];
  return 0;
}

void PlmPreInstr_GotoLinkIfShotWithSuperMissile(uint16 k) {  // 0x84DB64
  int16 v1;

  v1 = plm_timers[k >> 1] & 0xF00;
  if (v1 == 512) {
    plm_room_arguments[k >> 1] = 119;
  } else if (v1 != 256) {
    return;
  }
  int v2 = k >> 1;
  plm_timers[v2] = 0;
  plm_instr_list_ptrs[v2] = plm_instruction_list_link_reg[v2];
  plm_instruction_timer[v2] = 1;
}

void SetPlmVarPtr(uint16 k, uint16 a) {
  *(unaligned_uint16 *)&g_ram[plm_variable[k >> 1]] = a;
}

const uint8 *PlmInstr_DamageDraygonTurret(const uint8 *plmp, uint16 k) {  // 0x84DB8E
  SetPlmVarPtr(k, 1);
  uint16 v2 = plm_block_indices[k >> 1];
  WriteLevelDataBlockTypeAndBts(v2, 0xA003);
  WriteLevelDataBlockTypeAndBts(room_width_in_blocks * 2 + v2, 0xA003);
  return plmp;
}

const uint8 *PlmInstr_DamageDraygonTurretFacingDownRight(const uint8 *plmp, uint16 k) {  // 0x84DBB8
  SetPlmVarPtr(k, 1);
  uint16 v2 = plm_block_indices[k >> 1];
  WriteLevelDataBlockTypeAndBts(v2, 0xA003);
  WriteLevelDataBlockTypeAndBts(v2 + 2, 0xA003);
  uint16 v3 = plm_block_indices[plm_id >> 1];
  uint16 v4 = room_width_in_blocks * 2 + v3;
  WriteLevelDataBlockTypeAndBts(v4, 0xA003);
  WriteLevelDataBlockTypeAndBts(v4 + 2, 0);
  return plmp;
}

const uint8 *PlmInstr_DamageDraygonTurretFacingUpRight(const uint8 *plmp, uint16 k) {  // 0x84DBF7
  SetPlmVarPtr(k, 1);
  uint16 v2 = plm_block_indices[k >> 1];
  WriteLevelDataBlockTypeAndBts(v2, 0xA003);
  WriteLevelDataBlockTypeAndBts(v2 + 2, 0);
  uint16 v4 = room_width_in_blocks * 2 + v2;
  WriteLevelDataBlockTypeAndBts(v4, 0xA003);
  WriteLevelDataBlockTypeAndBts(v4 + 2, 0xA003);
  return plmp;
}

const uint8 *PlmInstr_DamageDraygonTurret2(const uint8 *plmp, uint16 k) {  // 0x84DC36
  SetPlmVarPtr(k, 1);
  uint16 v2 = plm_block_indices[k >> 1];
  WriteLevelDataBlockTypeAndBts(v2, 0xA003);
  WriteLevelDataBlockTypeAndBts(room_width_in_blocks * 2 + v2, 0xA003);
  return plmp;
}

const uint8 *PlmInstr_DamageDraygonTurretFacingDownLeft(const uint8 *plmp, uint16 k) {  // 0x84DC60
  SetPlmVarPtr(k, 1);
  uint16 v2 = plm_block_indices[k >> 1];
  WriteLevelDataBlockTypeAndBts(v2, 0xA003);
  WriteLevelDataBlockTypeAndBts(v2 - 2, 0xA003);
  uint16 v4 = room_width_in_blocks * 2 + v2;
  WriteLevelDataBlockTypeAndBts(v4, 0xA003);
  WriteLevelDataBlockTypeAndBts(v4 - 2, 0);
  return plmp;
}

const uint8 *PlmInstr_DamageDraygonTurretFacingUpLeft(const uint8 *plmp, uint16 k) {  // 0x84DC9F
  SetPlmVarPtr(k, 1);
  uint16 v2 = plm_block_indices[k >> 1];
  WriteLevelDataBlockTypeAndBts(v2, 0xA003);
  WriteLevelDataBlockTypeAndBts(v2 - 2, 0);
  uint16 v4 = v2 + room_width_in_blocks * 2;
  WriteLevelDataBlockTypeAndBts(v4, 0xA003);
  WriteLevelDataBlockTypeAndBts(v4 - 2, 0xA003);
  return plmp;
}

uint8 PlmSetup_DraygonCannonFacingRight(uint16 j) {  // 0x84DE94
  int v1 = j >> 1;
  plm_variable[v1] = plm_room_arguments[v1];
  plm_room_arguments[v1] = 0;
  uint16 v2 = plm_block_indices[v1];
  WriteLevelDataBlockTypeAndBts(v2, 0xC044);
  WriteLevelDataBlockTypeAndBts(room_width_in_blocks * 2 + v2, 0xD0FF);
  return 0;
}

uint8 PlmSetup_DraygonCannonFacingDiagonalRight(uint16 j) {  // 0x84DEB9
  int v1 = j >> 1;
  plm_variable[v1] = plm_room_arguments[v1];
  plm_room_arguments[v1] = 0;
  uint16 v2 = plm_block_indices[v1];
  WriteLevelDataBlockTypeAndBts(v2, 0xC044);
  WriteLevelDataBlockTypeAndBts(v2 + 2, 0x50FF);
  uint16 v3 = room_width_in_blocks * 2 + v2;
  WriteLevelDataBlockTypeAndBts(v3, 0xD0FF);
  WriteLevelDataBlockTypeAndBts(v3 + 2, 0xD0FF);
  return 0;
}

uint8 PlmSetup_DraygonCannonFacingLeft(uint16 j) {  // 0x84DEF0
  int v1 = j >> 1;
  plm_variable[v1] = plm_room_arguments[v1];
  plm_room_arguments[v1] = 0;
  uint16 v2 = plm_block_indices[v1];
  WriteLevelDataBlockTypeAndBts(v2, 0xC044);
  WriteLevelDataBlockTypeAndBts(room_width_in_blocks * 2 + v2, 0xD0FF);
  return 0;
}

uint8 PlmSetup_DraygonCannonFacingDiagonalLeft(uint16 j) {  // 0x84DF15
  int v1 = j >> 1;
  plm_variable[v1] = plm_room_arguments[v1];
  plm_room_arguments[v1] = 0;
  uint16 v2 = plm_block_indices[v1];
  WriteLevelDataBlockTypeAndBts(v2, 0xC044);
  WriteLevelDataBlockTypeAndBts(v2 - 2, 0x5001);
  uint16 v3 = room_width_in_blocks * 2 + v2;
  WriteLevelDataBlockTypeAndBts(v3, 0xD0FF);
  WriteLevelDataBlockTypeAndBts(v3 - 2, 0xD0FF);
  return 0;
}

uint8 PlmSetup_DraygonCannon(uint16 j) {  // 0x84DF4C
  int v1 = j >> 1;
  plm_variable[v1] = plm_room_arguments[v1];
  plm_room_arguments[v1] = 3;
  return 0;
}

void PlmPreInstr_GotoLinkIfTriggered(uint16 k) {  // 0x84DF89
  int v1 = k >> 1;
  if (LOBYTE(plm_timers[v1]) == 255) {
    plm_pre_instrs[v1] = FUNC16(PlmPreInstr_nullsub_301);
    plm_instr_list_ptrs[v1] = plm_instruction_list_link_reg[v1];
    plm_instruction_timer[v1] = 1;
  }
}

void PlmPreInstr_WakeIfTriggered(uint16 k) {  // 0x84DFE6
  int v1 = k >> 1;
  uint16 v2 = plm_timers[v1];
  if (v2 != 768 && (uint8)v2 == 255) {
    plm_timers[v1] = 0;
    ++plm_instr_list_ptrs[v1];
    ++plm_instr_list_ptrs[v1];
    plm_instruction_timer[v1] = 1;
  }
}

const uint8 *PlmInstr_DrawItemFrame_Common(const uint8 *plmp, uint16 k) {  // 0x84E07F
  int v2 = k >> 1;
  plm_instruction_timer[v2] = 4;
  plm_instr_list_ptrs[v2] = plmp - RomBankBase(0x84);
  ProcessPlmDrawInstruction(k);
  uint16 v3 = plm_id;
  CalculatePlmBlockCoords(plm_id);
  DrawPlm(v3);
  return 0;
}

const uint8 *PlmInstr_DrawItemFrame0(const uint8 *plmp, uint16 k) {  // 0x84E04F
  plm_instruction_draw_ptr[k >> 1] = off_84E05F[plm_variables[k >> 1] >> 1];
  return PlmInstr_DrawItemFrame_Common(plmp, k);
}

const uint8 *PlmInstr_DrawItemFrame1(const uint8 *plmp, uint16 k) {  // 0x84E067
  plm_instruction_draw_ptr[k >> 1] = off_84E077[plm_variables[k >> 1] >> 1];
  return PlmInstr_DrawItemFrame_Common(plmp, k);
}

const uint8 *PlmInstr_ClearChargeBeamCounter(const uint8 *plmp, uint16 k) {  // 0x84E29D
  flare_counter = 0;
  return plmp;
}

const uint8 *PlmInstr_E63B(const uint8 *plmp, uint16 k) {  // 0x84E63B
  fx_y_vel = -32;
  return plmp;
}

uint8 sub_84EE4D(uint16 j) {  // 0x84EE4D
  return sub_84EE5F(j, 8);
}

uint8 sub_84EE52(uint16 j) {  // 0x84EE52
  return sub_84EE5F(j, 0xA);
}

uint8 sub_84EE57(uint16 j) {  // 0x84EE57
  return sub_84EE5F(j, 0xC);
}

uint8 sub_84EE5C(uint16 j) {  // 0x84EE5C
  return sub_84EE5F(j, 0xE);
}

uint8 sub_84EE5F(uint16 j, uint16 a) {  // 0x84EE5F
  plm_variables[j >> 1] = a;
  return sub_84EE64(j);
}

uint8 sub_84EE64(uint16 j) {  // 0x84EE64
  WriteLevelDataBlockTypeAndBts(plm_block_indices[j >> 1], 0x45);
  ++global_number_of_items_loaded_ctr;
  return 0;
}

uint8 sub_84EE77(uint16 j) {  // 0x84EE77
  return sub_84EE89(j, 8);
}

uint8 sub_84EE7C(uint16 j) {  // 0x84EE7C
  return sub_84EE89(j, 0xA);
}

uint8 sub_84EE81(uint16 j) {  // 0x84EE81
  return sub_84EE89(j, 0xC);
}

uint8 sub_84EE86(uint16 j) {  // 0x84EE86
  return sub_84EE89(j, 0xE);
}

uint8 sub_84EE89(uint16 j, uint16 a) {  // 0x84EE89
  plm_variables[j >> 1] = a;
  return sub_84EE8E(j);
}

uint8 sub_84EE8E(uint16 j) {  // 0x84EE8E
  int v1 = j >> 1;
  WriteLevelDataBlockTypeAndBts(plm_block_indices[v1], 0xC045);
  plm_variable[v1] = level_data[plm_block_indices[v1] >> 1];
  ++global_number_of_items_loaded_ctr;
  return 0;
}

uint8 sub_84EEAB(uint16 v0) {  // 0x84EEAB
  int i;

  if (time_is_frozen_flag) {
    plm_header_ptr[v0 >> 1] = 0;
  } else {
    int v1 = v0 >> 1;
    uint16 v2 = plm_block_indices[v1];
    plm_block_indices[v1] = 0;
    for (i = 78; i >= 0; i -= 2) {
      if (v2 == plm_block_indices[i >> 1])
        break;
    }
    plm_timers[i >> 1] = 255;
  }
  return 0;
}


uint8 CallPlmHeaderFunc(uint32 ea, uint16 j) {
  switch (ea) {
  case fnnullsub_67:
  case fnnullsub_290:
  case fnnullsub_68:
  case fnnullsub_84BAFA:
  case fnnullsub_71:
  case fnnullsub_72:
  case fnnullsub_69: return 0;
  case fnPlmSetup_CrumbleBotwoonWall: return PlmSetup_CrumbleBotwoonWall(j);
  case fnPlmSetup_SetrupWreckedShipEntrance: return PlmSetup_SetrupWreckedShipEntrance(j);
  case fnPlmSetup_BTS_Brinstar_0x80_Floorplant: return PlmSetup_BTS_Brinstar_0x80_Floorplant(j);
  case fnPlmSetup_BTS_Brinstar_0x81_Ceilingplant: return PlmSetup_BTS_Brinstar_0x81_Ceilingplant(j);
  case fnPlmSetup_B6D3_MapStation: return PlmSetup_B6D3_MapStation(j);
  case fnPlmSetup_Bts47_MapStationRightAccess: return PlmSetup_Bts47_MapStationRightAccess(j);
  case fnPlmSetup_Bts4_MapStationLeftAccess: return PlmSetup_Bts4_MapStationLeftAccess(j);
  case fnPlmSetup_PlmB6DF_EnergyStation: return PlmSetup_PlmB6DF_EnergyStation(j);
  case fnPlmSetup_PlmB6EB_EnergyStation: return PlmSetup_PlmB6EB_EnergyStation(j);
  case fnPlmSetup_B6E3_EnergyStationRightAccess: return PlmSetup_B6E3_EnergyStationRightAccess(j);
  case fnPlmSetup_B6E7_EnergyStationLeftAccess: return PlmSetup_B6E7_EnergyStationLeftAccess(j);
  case fnPlmSetup_B6EF_MissileStationRightAccess: return PlmSetup_B6EF_MissileStationRightAccess(j);
  case fnPlmSetup_B6F3_MissileStationLeftAccess: return PlmSetup_B6F3_MissileStationLeftAccess(j);
  case fnPlmSetup_B638_Rightwards_Extension: return PlmSetup_B638_Rightwards_Extension(j);
  case fnPlmSetup_B63F_Leftwards_Extension: return PlmSetup_B63F_Leftwards_Extension(j);
  case fnPlmSetup_B643_Downwards_Extension: return PlmSetup_B643_Downwards_Extension(j);
  case fnPlmSetup_B647_Upwards_Extension: return PlmSetup_B647_Upwards_Extension(j);
  case fnPlmSetup_B703_ScrollPLM: return PlmSetup_B703_ScrollPLM(j);
  case fnPlmSetup_B707_SolidScrollPLM: return PlmSetup_B707_SolidScrollPLM(j);
  case fnPlmSetup_B6FF_ScrollBlockTouch: return PlmSetup_B6FF_ScrollBlockTouch(j);
  case fnPlmSetup_DeactivatePlm: return PlmSetup_DeactivatePlm(j);
  case fnPlmSetup_ReturnCarryClear: return PlmSetup_ReturnCarryClear(j);
  case fnPlmSetup_ReturnCarrySet: return PlmSetup_ReturnCarrySet(j);
  case fnPlmSetup_D094_EnemyBreakableBlock: return PlmSetup_D094_EnemyBreakableBlock(j);
  case fnUNUSED_sub_84B3E3: return UNUSED_sub_84B3E3(j);
  case fnPlmSetup_B70F_IcePhysics: return PlmSetup_B70F_IcePhysics(j);
  case fnPlmSetup_QuicksandSurface: return PlmSetup_QuicksandSurface(j);
  case fnPlmSetup_B71F_SubmergingQuicksand: return PlmSetup_B71F_SubmergingQuicksand(j);
  case fnPlmSetup_B723_SandfallsSlow: return PlmSetup_B723_SandfallsSlow(j);
  case fnPlmSetup_B727_SandFallsFast: return PlmSetup_B727_SandFallsFast(j);
  case fnPlmSetup_QuicksandSurfaceB: return PlmSetup_QuicksandSurfaceB(j);
  case fnPlmSetup_B737_SubmergingQuicksand: return PlmSetup_B737_SubmergingQuicksand(j);
  case fnPlmSetup_B73B_B73F_SandFalls: return PlmSetup_B73B_B73F_SandFalls(j);
  case fnPlmSetup_ClearShitroidInvisibleWall: return PlmSetup_ClearShitroidInvisibleWall(j);
  case fnPlmSetup_B767_ClearShitroidInvisibleWall: return PlmSetup_B767_ClearShitroidInvisibleWall(j);
  case fnPlmSetup_B76B_SaveStationTrigger: return PlmSetup_B76B_SaveStationTrigger(j);
  case fnPlmSetup_B76F_SaveStation: return PlmSetup_B76F_SaveStation(j);
  case fnPlmSetup_MotherBrainRoomEscapeDoor: return PlmSetup_MotherBrainRoomEscapeDoor(j);
  case fnPlmSetup_B7EB_EnableSoundsIn32Frames: return PlmSetup_B7EB_EnableSoundsIn32Frames(j);
  case fnPlmSetup_SpeedBoosterEscape: return PlmSetup_SpeedBoosterEscape(j);
  case fnPlmSetup_ShaktoolsRoom: return PlmSetup_ShaktoolsRoom(j);
  case fnPlmSetup_B974: return PlmSetup_B974(j);
  case fnPlmSetup_B9C1_CrittersEscapeBlock: return PlmSetup_B9C1_CrittersEscapeBlock(j);
  case fnPlmSetup_B9ED_CrittersEscapeBlock: return PlmSetup_B9ED_CrittersEscapeBlock(j);
  case fnsub_84B9F1: return sub_84B9F1(j);
  case fnPlmSetup_BB30_CrateriaMainstreetEscape: return PlmSetup_BB30_CrateriaMainstreetEscape(j);
  case fnPlmSetup_C806_LeftGreenGateTrigger: return PlmSetup_C806_LeftGreenGateTrigger(j);
  case fnPlmSetup_C80A_RightGreenGateTrigger: return PlmSetup_C80A_RightGreenGateTrigger(j);
  case fnPlmSetup_C80E_LeftRedGateTrigger: return PlmSetup_C80E_LeftRedGateTrigger(j);
  case fnPlmSetup_C812_RightRedGateTrigger: return PlmSetup_C812_RightRedGateTrigger(j);
  case fnPlmSetup_C81E_LeftYellowGateTrigger: return PlmSetup_C81E_LeftYellowGateTrigger(j);
  case fnPlmSetup_C822_RightYellowGateTrigger: return PlmSetup_C822_RightYellowGateTrigger(j);
  case fnPlmSetup_C816_LeftBlueGateTrigger: return PlmSetup_C816_LeftBlueGateTrigger(j);
  case fnPlmSetup_C81A_RightBlueGateTrigger: return PlmSetup_C81A_RightBlueGateTrigger(j);
  case fnPlmSetup_C82A_DownwardsClosedGate: return PlmSetup_C82A_DownwardsClosedGate(j);
  case fnPlmSetup_C832_UpwardsClosedGate: return PlmSetup_C832_UpwardsClosedGate(j);
  case fnPlmSetup_C826_DownwardsOpenGate: return PlmSetup_C826_DownwardsOpenGate(j);
  case fnPlmSetup_C82E_UpwardsOpenGate: return PlmSetup_C82E_UpwardsOpenGate(j);
  case fnPlmSetup_C836_DownwardsGateShootblock: return PlmSetup_C836_DownwardsGateShootblock(j);
  case fnPlmSetup_C73A_UpwardsGateShootblock: return PlmSetup_C73A_UpwardsGateShootblock(j);
  case fnPlmSetup_C794_GreyDoor: return PlmSetup_C794_GreyDoor(j);
  case fnPlmSetup_Door_Colored: return PlmSetup_Door_Colored(j);
  case fnPlmSetup_Door_Blue: return PlmSetup_Door_Blue(j);
  case fnPlmSetup_Door_Strange: return PlmSetup_Door_Strange(j);
  case fnPlmSetup_D028_D02C_Unused: return PlmSetup_D028_D02C_Unused(j);
  case fnPlmSetup_RespawningSpeedBoostBlock: return PlmSetup_RespawningSpeedBoostBlock(j);
  case fnPlmSetup_RespawningCrumbleBlock: return PlmSetup_RespawningCrumbleBlock(j);
  case fnPlmSetup_RespawningShotBlock: return PlmSetup_RespawningShotBlock(j);
  case fnPlmSetup_RespawningBombBlock: return PlmSetup_RespawningBombBlock(j);
  case fnPlmSetup_RespawningBombBlock2: return PlmSetup_RespawningBombBlock2(j);
  case fnPlmSetup_RespawningPowerBombBlock: return PlmSetup_RespawningPowerBombBlock(j);
  case fnPlmSetup_D08C_SuperMissileBlockRespawning: return PlmSetup_D08C_SuperMissileBlockRespawning(j);
  case fnPlmSetup_D08C_CrumbleBlock: return PlmSetup_D08C_CrumbleBlock(j);
  case fnPlmSetup_D0DC_BreakableGrappleBlock: return PlmSetup_D0DC_BreakableGrappleBlock(j);
  case fnPlmSetup_D0D8_SetVFlag: return PlmSetup_D0D8_SetVFlag(j);
  case fnPlmSetup_D0D8_ClearVflag: return PlmSetup_D0D8_ClearVflag(j);
  case fnPlmSetup_D0E8_GiveSamusDamage: return PlmSetup_D0E8_GiveSamusDamage(j);
  case fnPlmSetup_D113_LowerNorfairChozoRoomPlug: return PlmSetup_D113_LowerNorfairChozoRoomPlug(j);
  case fnPlmSetup_D127: return PlmSetup_D127(j);
  case fnPlmSetup_D138: return PlmSetup_D138(j);
  case fnPlmSetup_D6DA_LowerNorfairChozoHandTrigger: return PlmSetup_D6DA_LowerNorfairChozoHandTrigger(j);
  case fnPlmSetup_MotherBrainGlass: return PlmSetup_MotherBrainGlass(j);
  case fnPlmSetup_DeletePlmIfAreaTorizoDead: return PlmSetup_DeletePlmIfAreaTorizoDead(j);
  case fnPlmSetup_MakeBllockChozoHandTrigger: return PlmSetup_MakeBllockChozoHandTrigger(j);
  case fnPlmSetup_D6F2_WreckedShipChozoHandTrigger: return PlmSetup_D6F2_WreckedShipChozoHandTrigger(j);
  case fnPlmSetup_D700_MakePlmAirBlock_Unused: return PlmSetup_D700_MakePlmAirBlock_Unused(j);
  case fnPlmSetup_D704_AlteranateLowerNorfairChozoHand_Unused: return PlmSetup_D704_AlteranateLowerNorfairChozoHand_Unused(j);
  case fnPlmSetup_D708_LowerNorfairChozoBlockUnused: return PlmSetup_D708_LowerNorfairChozoBlockUnused(j);
  case fnPlmSetup_D70C_NoobTube: return PlmSetup_D70C_NoobTube(j);
  case fnPlmSetup_EyeDoorEye: return PlmSetup_EyeDoorEye(j);
  case fnPlmSetup_EyeDoor: return PlmSetup_EyeDoor(j);
  case fnPlmSetup_SetMetroidRequiredClearState: return PlmSetup_SetMetroidRequiredClearState(j);
  case fnPlmSetup_DraygonCannonFacingRight: return PlmSetup_DraygonCannonFacingRight(j);
  case fnPlmSetup_DraygonCannonFacingDiagonalRight: return PlmSetup_DraygonCannonFacingDiagonalRight(j);
  case fnPlmSetup_DraygonCannonFacingLeft: return PlmSetup_DraygonCannonFacingLeft(j);
  case fnPlmSetup_DraygonCannonFacingDiagonalLeft: return PlmSetup_DraygonCannonFacingDiagonalLeft(j);
  case fnPlmSetup_DraygonCannon: return PlmSetup_DraygonCannon(j);
  case fnsub_84EE4D: return sub_84EE4D(j);
  case fnsub_84EE52: return sub_84EE52(j);
  case fnsub_84EE57: return sub_84EE57(j);
  case fnsub_84EE5C: return sub_84EE5C(j);
  case fnsub_84EE64: return sub_84EE64(j);
  case fnsub_84EE77: return sub_84EE77(j);
  case fnsub_84EE7C: return sub_84EE7C(j);
  case fnsub_84EE81: return sub_84EE81(j);
  case fnsub_84EE86: return sub_84EE86(j);
  case fnsub_84EE8E: return sub_84EE8E(j);
  case fnsub_84EEAB: return sub_84EEAB(j);
  default: return Unreachable();
  }
}

void CallPlmPreInstr(uint32 ea, uint16 k) {
  switch (ea) {
  case fnPlmPreInstr_nullsub_60: return;
  case fnPlmPreInstr_nullsub_301: return;
  case fnPlmPreInstr_Empty: return;
  case fnPlmPreInstr_Empty2: return;
  case fnPlmPreInstr_Empty3: return;
  case fnPlmPreInstr_Empty4: return;
  case fnPlmPreInstr_Empty5: return;
  case fnnullsub_351: return;
  case fnnullsub_84BAFA: return;
  case fnPlmSetup_BTS_Brinstar_0x80_Floorplant: PlmSetup_BTS_Brinstar_0x80_Floorplant(k); return;
  case fnPlmSetup_BTS_Brinstar_0x81_Ceilingplant: PlmSetup_BTS_Brinstar_0x81_Ceilingplant(k); return;
  case fnPlmPreInstr_B7EB_DecTimerEnableSoundsDeletePlm: PlmPreInstr_B7EB_DecTimerEnableSoundsDeletePlm(k); return;
  case fnPlmPreInstr_WakeAndLavaIfBoosterCollected: PlmPreInstr_WakeAndLavaIfBoosterCollected(k); return;
  case fnPlmPreInstr_WakePLMAndStartFxMotionSamusFarLeft: PlmPreInstr_WakePLMAndStartFxMotionSamusFarLeft(k); return;
  case fnPlmPreInstr_AdvanceLavaSamusMovesLeft: PlmPreInstr_AdvanceLavaSamusMovesLeft(k); return;
  case fnPlmPreInstr_ShaktoolsRoom: PlmPreInstr_ShaktoolsRoom(k); return;
  case fnPlmPreInstr_OldTourianEscapeShaftEscape: PlmPreInstr_OldTourianEscapeShaftEscape(k); return;
  case fnPlmPreInstr_EscapeRoomBeforeOldTourianEscapeShaft: PlmPreInstr_EscapeRoomBeforeOldTourianEscapeShaft(k); return;
  case fnPlmPreInstr_WakePlmIfTriggered: PlmPreInstr_WakePlmIfTriggered(k); return;
  case fnPlmPreInstr_WakePlmIfTriggeredOrSamusBelowPlm: PlmPreInstr_WakePlmIfTriggeredOrSamusBelowPlm(k); return;
  case fnPlmPreInstr_WakePlmIfTriggeredOrSamusAbovePlm: PlmPreInstr_WakePlmIfTriggeredOrSamusAbovePlm(k); return;
  case fnPlmPreInstr_DeletePlmAndSpawnTriggerIfBlockDestroyed: PlmPreInstr_DeletePlmAndSpawnTriggerIfBlockDestroyed(k); return;
  case fnPlmPreInstr_IncrementRoomArgIfShotBySuperMissile: PlmPreInstr_IncrementRoomArgIfShotBySuperMissile(k); return;
  case fnPlmPreInstr_WakePlmIfSamusHasBombs: PlmPreInstr_WakePlmIfSamusHasBombs(k); return;
  case fnPlmPreInstr_WakePlmIfRoomArgumentDoorIsSet: PlmPreInstr_WakePlmIfRoomArgumentDoorIsSet(k); return;
  case fnPlmPreInstr_GotoLinkIfShotWithSuperMissile: PlmPreInstr_GotoLinkIfShotWithSuperMissile(k); return;
  case fnPlmPreInstr_GotoLinkIfTriggered: PlmPreInstr_GotoLinkIfTriggered(k); return;
  case fnPlmPreInstr_WakeIfTriggered: PlmPreInstr_WakeIfTriggered(k); return;
  case fnPlmPreInstr_GoToLinkInstrIfShot: PlmPreInstr_GoToLinkInstrIfShot(k); return;
  case fnPlmPreInstr_GoToLinkInstrIfShotWithPowerBomb: PlmPreInstr_GoToLinkInstrIfShotWithPowerBomb(k); return;
  case fnPlmPreInstr_GoToLinkInstrIfShotWithAnyMissile: PlmPreInstr_GoToLinkInstrIfShotWithAnyMissile(k); return;
  case fnPlmPreInstr_GoToLinkInstrIfShotWithSuperMissile: PlmPreInstr_GoToLinkInstrIfShotWithSuperMissile(k); return;
  case fnPlmPreInstr_GoToLinkInstruction: PlmPreInstr_GoToLinkInstruction(k); return;
  case fnPlmPreInstr_PlayDudSound: PlmPreInstr_PlayDudSound(k); return;
  case fnPlmPreInstr_GotoLinkIfBoss1Dead: PlmPreInstr_GotoLinkIfBoss1Dead(k); return;
  case fnPlmPreInstr_GotoLinkIfMiniBossDead: PlmPreInstr_GotoLinkIfMiniBossDead(k); return;
  case fnPlmPreInstr_GotoLinkIfTorizoDead: PlmPreInstr_GotoLinkIfTorizoDead(k); return;
  case fnPlmPreInstr_GotoLinkIfEnemyDeathQuotaOk: PlmPreInstr_GotoLinkIfEnemyDeathQuotaOk(k); return;
  case fnPlmPreInstr_GotoLinkIfTourianStatueFinishedProcessing: PlmPreInstr_GotoLinkIfTourianStatueFinishedProcessing(k); return;
  case fnPlmPreInstr_GotoLinkIfCrittersEscaped: PlmPreInstr_GotoLinkIfCrittersEscaped(k); return;
  case fnPlmPreInstr_PositionSamusAndInvincible: PlmPreInstr_PositionSamusAndInvincible(k); return;
  case fnPlmPreInstr_WakeOnKeyPress: PlmPreInstr_WakeOnKeyPress(k); return;
  case fnnullsub_359: return;
  case fnnullsub_73:
  case fnnullsub_74:
  case fnnullsub_75:
  case fnnullsub_76:
  case fnnullsub_77:
  case fnnullsub_78:
  case fnnullsub_79:
  case fnnullsub_80:
  case fnnullsub_81:
  case fnlocret_848AE0: return;
  case fnPlmPreInstr_SetMetroidsClearState_Ev0x10: PlmPreInstr_SetMetroidsClearState_Ev0x10(k); return;
  case fnPlmPreInstr_SetMetroidsClearState_Ev0x11: PlmPreInstr_SetMetroidsClearState_Ev0x11(k); return;
  case fnPlmPreInstr_SetMetroidsClearState_Ev0x12: PlmPreInstr_SetMetroidsClearState_Ev0x12(k); return;
  case fnPlmPreInstr_SetMetroidsClearState_Ev0x13: PlmPreInstr_SetMetroidsClearState_Ev0x13(k); return;
  default: Unreachable();
  }
}

const uint8 *CallPlmInstr(uint32 ea, const uint8 *j, uint16 k) {
  switch (ea) {
  case fnPlmInstr_Sleep: return PlmInstr_Sleep(j, k);
  case fnPlmInstr_Delete: return PlmInstr_Delete(j, k);
  case fnPlmInstr_PreInstr: return PlmInstr_PreInstr(j, k);
  case fnPlmInstr_ClearPreInstr: return PlmInstr_ClearPreInstr(j, k);
  case fnPlmInstr_CallFunction: return PlmInstr_CallFunction(j, k);
  case fnPlmInstr_Goto: return PlmInstr_Goto(j, k);
  case fnPlmInstr_DecrementAndBranchNonzero: return PlmInstr_DecrementAndBranchNonzero(j, k);
  case fnPlmInstr_SetTimer: return PlmInstr_SetTimer(j, k);
  case fnPlmInstr_LoadItemPlmGfx: return PlmInstr_LoadItemPlmGfx(j, k);
  case fnPlmInstr_CopyFromRamToVram: return PlmInstr_CopyFromRamToVram(j, k);
  case fnPlmInstr_GotoIfBossBitSet: return PlmInstr_GotoIfBossBitSet(j, k);
  case fnPlmInstr_GotoIfEventSet: return PlmInstr_GotoIfEventSet(j, k);
  case fnPlmInstr_SetEvent: return PlmInstr_SetEvent(j, k);
  case fnPlmInstr_GotoIfChozoSet: return PlmInstr_GotoIfChozoSet(j, k);
  case fnPlmInstr_SetRoomChozoBit: return PlmInstr_SetRoomChozoBit(j, k);
  case fnPlmInstr_GotoIfItemBitSet: return PlmInstr_GotoIfItemBitSet(j, k);
  case fnPlmInstr_SetItemBit: return PlmInstr_SetItemBit(j, k);
  case fnPlmInstr_PickupBeamAndShowMessage: return PlmInstr_PickupBeamAndShowMessage(j, k);
  case fnPlmInstr_PickupEquipmentAndShowMessage: return PlmInstr_PickupEquipmentAndShowMessage(j, k);
  case fnPlmInstr_PickupEquipmentAddGrappleShowMessage: return PlmInstr_PickupEquipmentAddGrappleShowMessage(j, k);
  case fnPlmInstr_PickupEquipmentAddXrayShowMessage: return PlmInstr_PickupEquipmentAddXrayShowMessage(j, k);
  case fnPlmInstr_CollectHealthEnergyTank: return PlmInstr_CollectHealthEnergyTank(j, k);
  case fnPlmInstr_CollectHealthReserveTank: return PlmInstr_CollectHealthReserveTank(j, k);
  case fnPlmInstr_CollectAmmoMissileTank: return PlmInstr_CollectAmmoMissileTank(j, k);
  case fnPlmInstr_CollectAmmoSuperMissileTank: return PlmInstr_CollectAmmoSuperMissileTank(j, k);
  case fnPlmInstr_CollectAmmoPowerBombTank: return PlmInstr_CollectAmmoPowerBombTank(j, k);
  case fnPlmInstr_SetLinkReg: return PlmInstr_SetLinkReg(j, k);
  case fnPlmInstr_Call: return PlmInstr_Call(j, k);
  case fnPlmInstr_Return: return PlmInstr_Return(j, k);
  case fnPlmInstr_GotoIfDoorBitSet: return PlmInstr_GotoIfDoorBitSet(j, k);
  case fnPlmInstr_IncrementDoorHitCounterAndJGE: return PlmInstr_IncrementDoorHitCounterAndJGE(j, k);
  case fnPlmInstr_IncrementArgumentAndJGE: return PlmInstr_IncrementArgumentAndJGE(j, k);
  case fnPlmInstr_SetBTS: return PlmInstr_SetBTS(j, k);
  case fnPlmInstr_DrawPlmBlock: return PlmInstr_DrawPlmBlock(j, k);
  case fnPlmInstr_DrawPlmBlock_: return PlmInstr_DrawPlmBlock(j, k);
  case fnPlmInstr_ProcessAirScrollUpdate: return PlmInstr_ProcessAirScrollUpdate(j, k);
  case fnPlmInstr_ProcessSolidScrollUpdate: return PlmInstr_ProcessSolidScrollUpdate(j, k);
  case fnPlmInstr_QueueMusic: return PlmInstr_QueueMusic(j, k);
  case fnPlmInstr_ClearMusicQueueAndQueueTrack: return PlmInstr_ClearMusicQueueAndQueueTrack(j, k);
  case fnPlmInstr_QueueSfx1_Max6: return PlmInstr_QueueSfx1_Max6(j, k);
  case fnPlmInstr_QueueSfx2_Max6: return PlmInstr_QueueSfx2_Max6(j, k);
  case fnPlmInstr_QueueSfx3_Max6: return PlmInstr_QueueSfx3_Max6(j, k);
  case fnPlmInstr_QueueSfx1_Max15: return PlmInstr_QueueSfx1_Max15(j, k);
  case fnPlmInstr_QueueSfx2_Max15: return PlmInstr_QueueSfx2_Max15(j, k);
  case fnPlmInstr_QueueSfx3_Max15: return PlmInstr_QueueSfx3_Max15(j, k);
  case fnPlmInstr_QueueSfx1_Max3: return PlmInstr_QueueSfx1_Max3(j, k);
  case fnPlmInstr_QueueSfx2_Max3: return PlmInstr_QueueSfx2_Max3(j, k);
  case fnPlmInstr_QueueSfx_Max3: return PlmInstr_QueueSfx_Max3(j, k);
  case fnPlmInstr_QueueSfx1_Max9: return PlmInstr_QueueSfx1_Max9(j, k);
  case fnPlmInstr_QueueSfx2_Max9: return PlmInstr_QueueSfx2_Max9(j, k);
  case fnPlmInstr_QueueSfx3_Max9: return PlmInstr_QueueSfx3_Max9(j, k);
  case fnPlmInstr_QueueSfx1_Max1: return PlmInstr_QueueSfx1_Max1(j, k);
  case fnPlmInstr_QueueSfx2_Max1: return PlmInstr_QueueSfx2_Max1(j, k);
  case fnPlmInstr_QueueSfx3_Max1: return PlmInstr_QueueSfx3_Max1(j, k);
  case fnPlmInstr_ActivateMapStation: return PlmInstr_ActivateMapStation(j, k);
  case fnPlmInstr_ActivateEnergyStation: return PlmInstr_ActivateEnergyStation(j, k);
  case fnPlmInstr_ActivateMissileStation: return PlmInstr_ActivateMissileStation(j, k);
  case fnPlmInstr_ActivateSaveStationAndGotoIfNo: return PlmInstr_ActivateSaveStationAndGotoIfNo(j, k);
  case fnPlmInstr_GotoIfSamusNear: return PlmInstr_GotoIfSamusNear(j, k);
  case fnPlmInstr_MovePlmDownOneBlock: return PlmInstr_MovePlmDownOneBlock(j, k);
  case fnPlmInstr_Scroll_0_1_Blue: return PlmInstr_Scroll_0_1_Blue(j, k);
  case fnPlmInstr_MovePlmDownOneBlock_0: return PlmInstr_MovePlmDownOneBlock_0(j, k);
  case fnPlmInstr_DealDamage_2: return PlmInstr_DealDamage_2(j, k);
  case fnPlmInstr_GiveInvincibility: return PlmInstr_GiveInvincibility(j, k);
  case fnPlmInstr_Draw0x38FramesOfRightTreadmill: return PlmInstr_Draw0x38FramesOfRightTreadmill(j, k);
  case fnPlmInstr_Draw0x38FramesOfLeftTreadmill: return PlmInstr_Draw0x38FramesOfLeftTreadmill(j, k);
  case fnPlmInstr_GotoIfSamusHealthFull: return PlmInstr_GotoIfSamusHealthFull(j, k);
  case fnPlmInstr_GotoIfMissilesFull: return PlmInstr_GotoIfMissilesFull(j, k);
  case fnPlmInstr_PlaceSamusOnSaveStation: return PlmInstr_PlaceSamusOnSaveStation(j, k);
  case fnPlmInstr_DisplayGameSavedMessageBox: return PlmInstr_DisplayGameSavedMessageBox(j, k);
  case fnPlmInstr_EnableMovementAndSetSaveStationUsed: return PlmInstr_EnableMovementAndSetSaveStationUsed(j, k);
  case fnPlmInstr_SetCrittersEscapedEvent: return PlmInstr_SetCrittersEscapedEvent(j, k);
  case fnPlmInstr_JumpIfSamusHasNoBombs: return PlmInstr_JumpIfSamusHasNoBombs(j, k);
  case fnPlmInstr_MovePlmRight4Blocks: return PlmInstr_MovePlmRight4Blocks(j, k);
  case fnPlmInstr_ClearTrigger: return PlmInstr_ClearTrigger(j, k);
  case fnPlmInstr_SpawnEproj: return PlmInstr_SpawnEproj(j, k);
  case fnPlmInstr_WakeEprojAtPlmPos: return PlmInstr_WakeEprojAtPlmPos(j, k);
  case fnPlmInstr_SetGreyDoorPreInstr: return PlmInstr_SetGreyDoorPreInstr(j, k);
  case fnPlmInstr_FxBaseYPos_0x2D2: return PlmInstr_FxBaseYPos_0x2D2(j, k);
  case fnPlmInstr_GotoIfRoomArgLess: return PlmInstr_GotoIfRoomArgLess(j, k);
  case fnPlmInstr_SpawnFourMotherBrainGlass: return PlmInstr_SpawnFourMotherBrainGlass(j, k);
  case fnPlmInstr_SpawnTorizoStatueBreaking: return PlmInstr_SpawnTorizoStatueBreaking(j, k);
  case fnPlmInstr_QueueSong1MusicTrack: return PlmInstr_QueueSong1MusicTrack(j, k);
  case fnPlmInstr_TransferWreckedShipChozoSpikesToSlopes: return PlmInstr_TransferWreckedShipChozoSpikesToSlopes(j, k);
  case fnPlmInstr_TransferWreckedShipSlopesToChozoSpikes: return PlmInstr_TransferWreckedShipSlopesToChozoSpikes(j, k);
  case fnPlmInstr_EnableWaterPhysics: return PlmInstr_EnableWaterPhysics(j, k);
  case fnPlmInstr_SpawnN00bTubeCrackEproj: return PlmInstr_SpawnN00bTubeCrackEproj(j, k);
  case fnPlmInstr_DiagonalEarthquake: return PlmInstr_DiagonalEarthquake(j, k);
  case fnPlmInstr_Spawn10shardsAnd6n00bs: return PlmInstr_Spawn10shardsAnd6n00bs(j, k);
  case fnPlmInstr_ShootEyeDoorProjectileWithProjectileArg: return PlmInstr_ShootEyeDoorProjectileWithProjectileArg(j, k);
  case fnPlmInstr_SpawnEyeDoorSweatEproj: return PlmInstr_SpawnEyeDoorSweatEproj(j, k);
  case fnPlmInstr_SpawnTwoEyeDoorSmoke: return PlmInstr_SpawnTwoEyeDoorSmoke(j, k);
  case fnPlmInstr_SpawnEyeDoorSmokeProjectile: return PlmInstr_SpawnEyeDoorSmokeProjectile(j, k);
  case fnPlmInstr_MoveUpAndMakeBlueDoorFacingRight: return PlmInstr_MoveUpAndMakeBlueDoorFacingRight(j, k);
  case fnPlmInstr_MoveUpAndMakeBlueDoorFacingLeft: return PlmInstr_MoveUpAndMakeBlueDoorFacingLeft(j, k);
  case fnPlmInstr_DamageDraygonTurret: return PlmInstr_DamageDraygonTurret(j, k);
  case fnPlmInstr_DamageDraygonTurretFacingDownRight: return PlmInstr_DamageDraygonTurretFacingDownRight(j, k);
  case fnPlmInstr_DamageDraygonTurretFacingUpRight: return PlmInstr_DamageDraygonTurretFacingUpRight(j, k);
  case fnPlmInstr_DamageDraygonTurret2: return PlmInstr_DamageDraygonTurret2(j, k);
  case fnPlmInstr_DamageDraygonTurretFacingDownLeft: return PlmInstr_DamageDraygonTurretFacingDownLeft(j, k);
  case fnPlmInstr_DamageDraygonTurretFacingUpLeft: return PlmInstr_DamageDraygonTurretFacingUpLeft(j, k);
  case fnPlmInstr_DrawItemFrame0: return PlmInstr_DrawItemFrame0(j, k);
  case fnPlmInstr_DrawItemFrame1: return PlmInstr_DrawItemFrame1(j, k);
  case fnPlmInstr_DrawItemFrame_Common: return PlmInstr_DrawItemFrame_Common(j, k);
  case fnPlmInstr_ClearChargeBeamCounter: return PlmInstr_ClearChargeBeamCounter(j, k);
  case fnPlmInstr_ABD6: return PlmInstr_ABD6(j, k);
  case fnPlmInstr_E63B: return PlmInstr_E63B(j, k);
  case fnPlmInstr_SetBtsTo1: return PlmInstr_SetBtsTo1(j, k);
  case fnPlmInstr_DisableSamusControls: return PlmInstr_DisableSamusControls(j, k);
  case fnPlmInstr_EnableSamusControls: return PlmInstr_EnableSamusControls(j, k);
  default: Unreachable(); return NULL;
  }
}
