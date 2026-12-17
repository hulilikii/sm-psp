/* Host test: the timer is separated from the scene all or nothing, only on plain rows, and its OAM notes have a lifetime. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Sprite { int16_t x; uint8_t y, size; uint16_t attr; } Sprite;
typedef struct LineSnap { uint8_t forced, brightness, mathmask, objon, subobj, owm; } LineSnap;
enum { kDsIdle, kDsArmed, kDsHaveA, kDsWaitB, kDsPlay };
static int g_ds_state = kDsArmed;
static uint8_t g_ds_frames;
static Sprite g_spr[128];
static LineSnap g_lines[256];
static uint8_t g_ram[0x20000];
static int g_obj_adr1 = 0, g_obj_adr2 = 0x2000, g_empty_pt = -1, g_logs;
static bool EnsureTile(bool decode, int pt) { (void)decode; return pt == g_empty_pt; }
static void PspLog(const char *f, ...) { (void)f; g_logs++; }
#define SM_PSP_DOOR_SNAP 1
#include "/tmp/door_snap_timer.inc"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static uint8_t cs[256];
static uint16_t ct[256];

/* the same timer as the game's: 5 + 12 sprites of 8x8 (DrawTimer: the frame and 6 digits of 2 sprites) on rows 48..63, palette 5 */
static int Setup(int n) {
  memset(g_spr, 0, sizeof(g_spr));
  memset(g_spr_tmr, 0, sizeof(g_spr_tmr));
  memset(cs, 0, sizeof(cs));
  memset(ct, 0, sizeof(ct));
  for (int r = 0; r < 256; r++)
    g_lines[r] = (LineSnap){0, 15, 0, 1, 0, 0};
  for (int i = 0; i < n; i++)
    g_spr[i] = (Sprite){(int16_t)(8 + i * 8), (uint8_t)(48 + (i & 1) * 8), 8, (uint16_t)(0x3B00u | 0x0A00u | (0x1F0 + i))};
  g_tmr_ncand = n;
  for (int i = 0; i < n; i++)
    g_tmr_cand[i] = (uint8_t)i;
  g_tmr_hold = true;
  g_tmr_nq = 0;
  return n;
}
static int Held(void) { int h = 0; for (int i = 0; i < 128; i++) h += g_spr_tmr[i]; return h; }
static void None(const char *what) { if (Held() || g_tmr_nq) { printf("FAIL %s: separated %d sprites, %d tiles\n", what, Held(), g_tmr_nq); fails++; } }

int main(void) {
  Setup(17);
  TmrFinish(0, 224, cs, ct);
  CHECK(Held() == 17 && g_tmr_nq == 17 && g_tmr_pal == 5 && g_tmr_bright == 15);
  CHECK(g_tmr_q[0].x == 8 && g_tmr_q[0].y == 48 && g_tmr_q[1].y == 56);

  Setup(17); g_empty_pt = 0x2F3;  /* sprite 3: tile 0x1F3 = name table 1 (0x2000 words), 0xF3 * 16 words: an empty tile is not listed, the sprite is still held out */
  TmrFinish(0, 224, cs, ct);
  CHECK(Held() == 17 && g_tmr_nq == 16);
  g_empty_pt = -1;

  /* all or nothing */
  Setup(17); g_spr[7].y = 250; g_spr[7].size = 16; TmrFinish(0, 224, cs, ct); None("wrap");
  Setup(17); g_spr[10].attr ^= 0x0200; TmrFinish(0, 224, cs, ct); None("palette");
  Setup(17); for (int i = 0; i < 17; i++) { g_spr[i].size = 16; g_spr[i].y = 32; } TmrFinish(0, 224, cs, ct); None("tiles");  /* 68 tiles */
  Setup(17); TmrFinish(60, 224, cs, ct); None("rows outside the range");
  /* rows a sprite covers must be plain */
  Setup(17); g_lines[57].forced = 1; TmrFinish(0, 224, cs, ct); None("forced blank");
  Setup(17); g_lines[50].objon = 0; TmrFinish(0, 224, cs, ct); None("OBJ off");
  Setup(17); g_lines[62].owm = 1; TmrFinish(0, 224, cs, ct); None("OBJ window");
  Setup(17); g_lines[55].mathmask = 0x10; TmrFinish(0, 224, cs, ct); None("OBJ colour math");
  Setup(17); g_lines[55].mathmask = 0x07; TmrFinish(0, 224, cs, ct); CHECK(Held() == 17);  /* BG math only: fine */
  Setup(17); g_lines[49].subobj = 1; TmrFinish(0, 224, cs, ct); None("OBJ on the subscreen");
  Setup(17); g_lines[60].brightness = 14; TmrFinish(0, 224, cs, ct); None("brightness varies");
  Setup(17); cs[52] = 33; TmrFinish(0, 224, cs, ct); None("sprite limit");
  Setup(17); ct[52] = 35; TmrFinish(0, 224, cs, ct); None("sliver limit");
  /* rows no timer sprite covers do not matter */
  Setup(17); g_lines[100].forced = 1; g_lines[10].brightness = 3; cs[100] = 40; TmrFinish(0, 224, cs, ct); CHECK(Held() == 17);
  /* black: left in the scene */
  Setup(17); for (int r = 0; r < 256; r++) g_lines[r].brightness = 0; TmrFinish(0, 224, cs, ct); None("brightness 0");
  /* not a slide frame */
  Setup(17); g_tmr_hold = false; TmrFinish(0, 224, cs, ct); None("no slide");
  Setup(0); TmrFinish(0, 224, cs, ct); None("no timer");
  CHECK(g_logs == 7);  /* each reason is logged once */

  /* held frames: HELD_FRAME's ClearUnusedOam hides the whole OAM, so the tiles come from the last frame with the game's own OAM */
  g_ds_state = kDsArmed; g_ds_frames = 0;
  Setup(17); TmrBeginFrame(); CHECK(g_tmr_fresh && g_tmr_hold);
  TmrFinish(0, 224, cs, ct); CHECK(g_tmr_nq == 17 && g_tmr_keep && g_tmr_cn == 17);
  g_ds_state = kDsWaitB; g_ds_frames = 0;  /* the frame that loaded the new room: fresh again */
  Setup(17); TmrBeginFrame(); CHECK(g_tmr_fresh && !g_tmr_keep);
  TmrFinish(0, 224, cs, ct); CHECK(g_tmr_keep && g_tmr_cn == 17);
  g_ds_state = kDsPlay; g_ds_frames = 0;  /* a held frame: no timer in the OAM */
  Setup(0); TmrBeginFrame(); CHECK(!g_tmr_fresh && g_tmr_hold && g_tmr_nq == 0);
  TmrFinish(0, 224, cs, ct); TmrHeldRestore();
  CHECK(g_tmr_nq == 17 && g_tmr_pal == 5 && g_tmr_bright == 15 && g_tmr_q[0].x == 8 && g_tmr_q[1].y == 56);
  Setup(0); TmrBeginFrame(); g_empty_pt = 0x2F3; TmrHeldRestore(); CHECK(g_tmr_nq == 16); g_empty_pt = -1;  /* a tile that is empty now is not drawn */
  g_ds_state = kDsWaitB; g_ds_frames = 3;  /* a retry frame of the wait is held too */
  Setup(0); TmrBeginFrame(); CHECK(!g_tmr_fresh); TmrHeldRestore(); CHECK(g_tmr_nq == 17);
  /* a slide without a timer keeps nothing of an earlier one */
  g_ds_state = kDsArmed; g_ds_frames = 0;
  Setup(0); TmrBeginFrame(); TmrFinish(0, 224, cs, ct); CHECK(!g_tmr_keep);
  g_ds_state = kDsPlay;
  Setup(0); TmrBeginFrame(); TmrHeldRestore(); CHECK(g_tmr_nq == 0);
  /* the same when the fresh frame could not separate it (guard fails): the timer stays in the scene, so held frames draw nothing */
  g_ds_state = kDsArmed;
  Setup(17); g_lines[50].owm = 1; TmrBeginFrame(); TmrFinish(0, 224, cs, ct); CHECK(!g_tmr_keep && g_tmr_nq == 0);
  g_ds_state = kDsPlay; Setup(0); TmrBeginFrame(); TmrHeldRestore(); CHECK(g_tmr_nq == 0);
  g_ds_state = kDsIdle; Setup(17); TmrBeginFrame(); CHECK(!g_tmr_hold);
  g_ds_state = kDsHaveA; Setup(17); TmrBeginFrame(); CHECK(!g_tmr_hold);

  /* the notes: index and words, ended by the next OAM rebuild */
  memset(g_ram, 0, sizeof(g_ram));
  uint8_t *o = g_ram + 0x370 + 20 * 4;
  o[0] = 0x10; o[1] = 0x30; o[2] = 0xF8; o[3] = 0x3B | 0x0A;
  o[4] = 0x18; o[5] = 0x30; o[6] = 0xF7; o[7] = 0x3B | 0x0A;
  PspRenderer_DoorSnapTimerOam(20, 2);
  CHECK(TmrTagged(20, 0x3010, 0x3BF8 | 0x0A00) && TmrTagged(21, 0x3018, 0x3BF7 | 0x0A00));
  CHECK(!TmrTagged(22, 0, 0) && !TmrTagged(19, 0x3010, 0x3BF8 | 0x0A00));
  CHECK(!TmrTagged(20, 0x3011, 0x3BF8 | 0x0A00) && !TmrTagged(20, 0x3010, 0x3BF9));  /* another sprite at the index */
  PspRenderer_DoorSnapOamRebuilt();  /* a rebuild that does not draw the timer: the notes end */
  CHECK(!TmrTagged(20, 0x3010, 0x3BF8 | 0x0A00) && !TmrTagged(21, 0x3018, 0x3BF7 | 0x0A00));
  PspRenderer_DoorSnapTimerOam(126, 4);  /* indices wrap inside the 128 entries, never beyond */
  CHECK(g_tmr_oam[126].on && g_tmr_oam[127].on && g_tmr_oam[0].on && g_tmr_oam[1].on && !g_tmr_oam[2].on);

  if (fails) { printf("%d failures\n", fails); return 1; }
  printf("OK (timer separation: all or nothing, plain rows only, note lifetime)\n");
  return 0;
}
