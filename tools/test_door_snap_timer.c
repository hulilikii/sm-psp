/* Host test: the escape timer is separated from the scene all or nothing, only on plain rows, as the game's own 17 sprites; its OAM notes
 * have a lifetime; it is drawn at native size (8x8 PSP pixels per tile, one texel per pixel) at the place TmrPlace gives, the same
 * before, during and after a door slide. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Sprite { int16_t x; uint8_t y, size; uint16_t attr; } Sprite;
typedef struct LineSnap { uint8_t forced, brightness, mathmask, objon, subobj, owm; } LineSnap;
typedef struct TileVert { float u, v; int16_t x, y, z; } TileVert;
typedef struct ComposeSrc { const void *ptr; int psm, w, h, stride; } ComposeSrc;
enum { kDsIdle, kDsArmed, kDsHaveA, kDsWaitB, kDsPlay };
enum { kGameWidth = 256, kSrcRows = 224, kCompX = 60, kCompY = 1, kCompW = 360, kCompH = 270, kClutBright = 15, kPspWidth = 480, kPspHeight = 272 };
static int g_ds_state = kDsArmed;
static uint8_t g_ds_frames;
static Sprite g_spr[128];
static LineSnap g_lines[256];
static uint8_t g_ram[0x20000];
static int g_obj_adr1 = 0, g_obj_adr2 = 0x2000, g_empty_pt = -1, g_logs;
static bool EnsureTile(bool decode, int pt) { (void)decode; return pt == g_empty_pt; }
static void PspLog(const char *f, ...) { (void)f; g_logs++; }

/* libgu stand-ins: the draw is recorded (its vertices and the state it was made in), nothing else is */
enum { GU_SCISSOR_TEST, GU_TEXTURE_2D, GU_ALPHA_TEST, GU_BLEND, GU_ADD, GU_FIX, GU_ONE_MINUS_SRC_ALPHA, GU_TFX_MODULATE, GU_TCC_RGBA, GU_TFX_REPLACE, GU_TCC_RGB,
       GU_NEAREST, GU_LINEAR, GU_PSM_8888, GU_PSM_T4, GU_FALSE };
enum { kVtTile = 1 };
#define SWZ_FLAG(on) ((on) ? 1 : 0)
#define SM_PSP_SWZ_BG 0
static float g_uvh[2] = {0.5f, 0.5f};
static int g_scissor_mode = 2;
static uint32_t g_clutobj[16][8][16];
static uint8_t g_atlas4[16];
static uint8_t g_pool[1 << 14];
static int g_pool_n, g_filter = GU_LINEAR, g_blend, g_nodraw;
static uint32_t g_color = 0xffffffffu;
static TileVert g_dv[256];
static int g_dn, g_draws, g_filter_at_draw, g_blend_at_draw;
static uint32_t g_color_at_draw, g_clut0_at_draw;
static const uint32_t *g_clut;
static void *sceGuGetMemory(int n) { void *p = g_pool + g_pool_n; g_pool_n += (n + 3) & ~3; return p; }
static void sceGuEnable(int s) { if (s == GU_BLEND) g_blend = 1; }
static void sceGuDisable(int s) { if (s == GU_BLEND) g_blend = 0; }
static void sceGuScissor(int a, int b, int c, int d) { (void)a, (void)b, (void)c, (void)d; }
static void sceGuBlendFunc(int a, int b, int c, unsigned d, unsigned e) { (void)a, (void)b, (void)c, (void)d, (void)e; }
static void sceGuTexFunc(int a, int b) { (void)a, (void)b; }
static void sceGuColor(uint32_t c) { g_color = c; }
static void sceGuTexFilter(int a, int b) { (void)b; g_filter = a; }
static void sceGuClutMode(int a, int b, int c, int d) { (void)a, (void)b, (void)c, (void)d; }
static void sceGuClutLoad(int n, const void *p) { (void)n; g_clut = p; }
static void sceGuTexMode(int a, int b, int c, int d) { (void)a, (void)b, (void)c, (void)d; }
static void sceGuTexImage(int a, int b, int c, int d, const void *p) { (void)a, (void)b, (void)c, (void)d, (void)p; }
static void sceGuTexFlush(void) {}
static void GeDraw(int type, int n, const void *v) {
  (void)type;
  g_draws++;
  g_dn = n;
  memcpy(g_dv, v, (size_t)n * sizeof(TileVert));
  g_filter_at_draw = g_filter, g_blend_at_draw = g_blend, g_color_at_draw = g_color, g_clut0_at_draw = g_clut[0];
}

#define SM_PSP_DOOR_SNAP 1
#include "/tmp/timer_overlay.inc"
#include "/tmp/timer_ComposeQuad.inc"
#include "/tmp/timer_DrawTimerOverlay.inc"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static uint8_t cs[256];
static uint16_t ct[256];

/* $80:9FE8-A078 (DrawTimer): TIME, then minutes, seconds, centiseconds (tens and units). {dx, dy, tile & FFh}, all 8x8, attributes $3B00 | tile */
static const int kGlyph[17][3] = {
  {-16, -16, 0xF8}, {-24, -16, 0xF7}, {-32, -16, 0xF6}, {8, -8, 0xF5}, {-16, -8, 0xF4},
  {-32, 0, 0xEA}, {-32, -8, 0xE0}, {-24, 0, 0xEB}, {-24, -8, 0xE1}, {-8, 0, 0xEC}, {-8, -8, 0xE2},
  {0, 0, 0xED}, {0, -8, 0xE3}, {16, 0, 0xEE}, {16, -8, 0xE4}, {24, 0, 0xEF}, {24, -8, 0xE5},
};

/* the game's timer at (ox, oy) with `copies` copies of it from g_spr[0], all lines plain and at full brightness */
static int Setup(int ox, int oy, int copies) {
  memset(g_spr, 0, sizeof(g_spr));
  memset(g_spr_tmr, 0, sizeof(g_spr_tmr));
  memset(cs, 0, sizeof(cs));
  memset(ct, 0, sizeof(ct));
  for (int r = 0; r < 256; r++)
    g_lines[r] = (LineSnap){0, 15, 0, 1, 0, 0};
  int n = 0;
  for (int c = 0; c < copies; c++)
    for (int k = 0; k < 17; k++, n++) {
      g_spr[n] = (Sprite){(int16_t)(ox + kGlyph[k][0]), (uint8_t)(oy + kGlyph[k][1]), 8, (uint16_t)(0x3B00u | (unsigned)kGlyph[k][2])};
      g_tmr_cand[n] = (uint8_t)n;
      g_tmr_cxy[n] = (uint16_t)(ox | oy << 8);
    }
  g_tmr_ncand = n;
  g_tmr_hold = true;
  g_tmr_nq = 0;
  return n;
}
static int Held(void) { int h = 0; for (int i = 0; i < 128; i++) h += g_spr_tmr[i]; return h; }
static void None(const char *what) { if (Held() || g_tmr_nq) { printf("FAIL %s: separated %d sprites, %d tiles\n", what, Held(), g_tmr_nq); fails++; } }
static void Fin(void) { TmrFinish(0, 224, cs, ct); }

/* an independent placement: the picture scaled, the box centred / cornered on the scaled timer */
static void Expect(int ox, int oy, int srow0, int tx, int ty, float *x, float *y) {
  const float kx = 360.0f / 256.0f, ky = 270.0f / (float)(224 - srow0);
  if (tx == 0)  /* start: the box centre is where the scaled centre of the box is */
    *x = 60.0f + (float)ox * kx - 32.0f;
  else          /* rest: the box's top right corner is where the scaled corner is */
    *x = 60.0f + (float)(ox + 32) * kx - 64.0f;
  if (ty == 0)
    *y = 1.0f + (float)(oy - 4 - srow0) * ky - 12.0f;
  else
    *y = 1.0f + (float)(oy - 16 - srow0) * ky;
}

int main(void) {
  /* the endpoints are the game's: ClearTimerRam $80:9E93 puts the timer at $8000, $8000; ProcessTimer_MovingIntoPlace $80:9E58 stops it at $DC00, $3000 */
  CHECK(kTmrStartX == 0x80 && kTmrStartY == 0x80 && kTmrRestX == 0xDC && kTmrRestY == 0x30);

  /* the whole timer: 17 sprites, 64x24 box, one palette; the tiles keep their place in the box */
  Setup(0xDC, 0x30, 1);
  Fin();
  CHECK(Held() == 17 && g_tmr_nq == 17 && g_tmr_pal == 5 && g_tmr_bright == 15 && g_tmr_ox == 0xDC && g_tmr_oy == 0x30);
  CHECK(g_tmr_q[0].x == 0xDC - 16 && g_tmr_q[0].y == 0x30 - 16 && g_tmr_q[0].bx == 16 && g_tmr_q[0].by == 0);
  CHECK(g_tmr_q[2].bx == 0 && g_tmr_q[5].bx == 0 && g_tmr_q[5].by == 16 && g_tmr_q[16].bx == 56 && g_tmr_q[16].by == 8);
  for (int i = 0; i < g_tmr_nq; i++)
    CHECK(g_tmr_q[i].bx <= 56 && g_tmr_q[i].by <= 16);

  Setup(0xDC, 0x30, 1); g_empty_pt = 0x2F3;  /* sprite 3: tile 0x1F5 is the 4th; 0x2F3 = name table 1 (0x2000 words), tile 0xF3: none of the 17 */
  Fin();
  CHECK(Held() == 17 && g_tmr_nq == 17);
  Setup(0xDC, 0x30, 1); g_empty_pt = 0x2F5;  /* tile 0xF5 (sprite 3): an empty tile is not listed, the sprite is still held out */
  Fin();
  CHECK(Held() == 17 && g_tmr_nq == 16);
  g_empty_pt = -1;

  /* two copies, as in the Ceres elevator states (DrawTimer twice in one frame) */
  Setup(0xDC, 0x30, 2); Fin(); CHECK(Held() == 34 && g_tmr_nq == 34);
  Setup(0x80, 0x80, 1); Fin(); CHECK(Held() == 17 && g_tmr_ox == 0x80 && g_tmr_oy == 0x80 && g_tmr_q[0].bx == 16 && g_tmr_q[0].by == 0);

  /* all or nothing; rows the timer covers at (DC, 30) are 32..55 */
  Setup(0xDC, 0x30, 1); g_spr[7].y = 250; g_spr[7].size = 16; Fin(); None("wrap");
  Setup(0xDC, 0x30, 1); g_spr[10].attr ^= 0x0200; Fin(); None("palette");
  Setup(0xDC, 0x30, 3); g_tmr_ncand = 51; Fin(); None("tiles");  /* 51 tiles */
  Setup(0xDC, 0x30, 1); TmrFinish(40, 224, cs, ct); None("rows outside the range");
  Setup(0xDC, 0x30, 1); g_lines[50].forced = 1; Fin(); None("forced blank");
  Setup(0xDC, 0x30, 1); g_lines[33].objon = 0; Fin(); None("OBJ off");
  Setup(0xDC, 0x30, 1); g_lines[54].owm = 1; Fin(); None("OBJ window");
  Setup(0xDC, 0x30, 1); g_lines[44].mathmask = 0x10; Fin(); None("OBJ colour math");
  Setup(0xDC, 0x30, 1); g_lines[44].mathmask = 0x07; Fin(); CHECK(Held() == 17);  /* BG math only: fine */
  Setup(0xDC, 0x30, 1); g_lines[41].subobj = 1; Fin(); None("OBJ on the subscreen");
  Setup(0xDC, 0x30, 1); g_lines[52].brightness = 14; Fin(); None("brightness varies");
  Setup(0xDC, 0x30, 1); cs[44] = 33; Fin(); None("sprite limit");
  Setup(0xDC, 0x30, 1); ct[44] = 35; Fin(); None("sliver limit");
  /* rows no timer sprite covers do not matter */
  Setup(0xDC, 0x30, 1); g_lines[100].forced = 1; g_lines[10].brightness = 3; cs[100] = 40; Fin(); CHECK(Held() == 17);
  /* black: left in the scene */
  Setup(0xDC, 0x30, 1); for (int r = 0; r < 256; r++) g_lines[r].brightness = 0; Fin(); None("brightness 0");
  /* sprites that are not the timer's: another size, another position, outside the box */
  Setup(0xDC, 0x30, 1); g_spr[4].size = 16; Fin(); None("16x16");
  Setup(0xDC, 0x30, 1); g_tmr_cxy[9] = (uint16_t)(0xDB | 0x30 << 8); Fin(); None("two positions");
  Setup(0xDC, 0x30, 1); g_spr[2].x -= 8; Fin(); None("left of the box");
  Setup(0xDC, 0x30, 1); g_spr[16].x += 8; Fin(); None("right of the box");
  Setup(0xDC, 0x30, 1); g_spr[0].y -= 8; Fin(); None("above the box");
  Setup(0xDC, 0x30, 1); g_spr[5].y += 8; Fin(); None("below the box");
  /* no hold, no timer */
  Setup(0xDC, 0x30, 1); g_tmr_hold = false; Fin(); None("no hold");
  Setup(0xDC, 0x30, 0); Fin(); None("no timer");
  CHECK(g_logs == 8);  /* each of the 8 reasons is logged once */

  /* every GE frame holds the timer out of the scene, door slide or not */
  for (int st = kDsIdle; st <= kDsPlay; st++) {
    g_ds_state = st; g_ds_frames = 0;
    Setup(0xDC, 0x30, 1); TmrBeginFrame(); CHECK(g_tmr_hold);
    Fin(); CHECK(Held() == 17 && g_tmr_nq == 17);
  }

  /* held frames: HELD_FRAME's ClearUnusedOam hides the whole OAM, so the tiles come from the last frame with the game's own OAM */
  g_ds_state = kDsArmed; g_ds_frames = 0;
  Setup(0xDC, 0x30, 1); TmrBeginFrame(); CHECK(g_tmr_fresh && !g_tmr_held && g_tmr_hold);
  Fin(); CHECK(g_tmr_nq == 17 && g_tmr_keep && g_tmr_cn == 17 && g_tmr_cox == 0xDC && g_tmr_coy == 0x30);
  g_ds_state = kDsWaitB; g_ds_frames = 0;  /* the frame that loaded the new room: fresh again */
  Setup(0xDC, 0x30, 1); TmrBeginFrame(); CHECK(g_tmr_fresh && !g_tmr_held && !g_tmr_keep);
  Fin(); CHECK(g_tmr_keep && g_tmr_cn == 17);
  g_ds_state = kDsPlay; g_ds_frames = 0;  /* a held frame: no timer in the OAM */
  Setup(0xDC, 0x30, 0); TmrBeginFrame(); CHECK(!g_tmr_fresh && g_tmr_held && g_tmr_hold && g_tmr_nq == 0);
  Fin(); TmrHeldRestore();
  CHECK(g_tmr_nq == 17 && g_tmr_pal == 5 && g_tmr_bright == 15 && g_tmr_ox == 0xDC && g_tmr_oy == 0x30 && g_tmr_q[0].bx == 16 && g_tmr_q[5].by == 16);
  Setup(0xDC, 0x30, 0); TmrBeginFrame(); g_empty_pt = 0x2F5; TmrHeldRestore(); CHECK(g_tmr_nq == 16); g_empty_pt = -1;  /* a tile that is empty now is not drawn */
  g_ds_state = kDsWaitB; g_ds_frames = 3;  /* a retry frame of the wait is held too */
  Setup(0xDC, 0x30, 0); TmrBeginFrame(); CHECK(!g_tmr_fresh && g_tmr_held); TmrHeldRestore(); CHECK(g_tmr_nq == 17);
  /* a slide without a timer keeps nothing of an earlier one */
  g_ds_state = kDsArmed; g_ds_frames = 0;
  Setup(0, 0, 0); TmrBeginFrame(); Fin(); CHECK(!g_tmr_keep);
  g_ds_state = kDsPlay;
  Setup(0, 0, 0); TmrBeginFrame(); TmrHeldRestore(); CHECK(g_tmr_nq == 0);
  /* the same when the fresh frame could not separate it (guard fails): the timer stays in the scene, so held frames draw nothing */
  g_ds_state = kDsArmed;
  Setup(0xDC, 0x30, 1); g_lines[50].owm = 1; TmrBeginFrame(); Fin(); CHECK(!g_tmr_keep && g_tmr_nq == 0);
  g_ds_state = kDsPlay; Setup(0, 0, 0); TmrBeginFrame(); TmrHeldRestore(); CHECK(g_tmr_nq == 0);
  /* the kept list of a slide is never drawn by an ordinary frame (no ghost timer after the slide) */
  g_ds_state = kDsArmed; Setup(0xDC, 0x30, 1); TmrBeginFrame(); Fin(); CHECK(g_tmr_keep);
  for (int st = kDsIdle; st <= kDsHaveA; st++) {
    g_ds_state = st; Setup(0, 0, 0); TmrBeginFrame(); TmrHeldRestore(); CHECK(g_tmr_nq == 0 && !g_tmr_held);
  }

  /* the notes: index, both words and the position, ended by the next OAM rebuild; several DrawTimer calls of one rebuild all keep theirs */
  memset(g_ram, 0, sizeof(g_ram));
  uint8_t *o = g_ram + 0x370 + 20 * 4;
  o[0] = 0x10; o[1] = 0x30; o[2] = 0xF8; o[3] = 0x3B;
  o[4] = 0x18; o[5] = 0x30; o[6] = 0xF7; o[7] = 0x3B;
  PspRenderer_TimerOam(20, 2, 0xDC, 0x30);
  CHECK(TmrTagged(20, 0x3010, 0x3BF8) && TmrTagged(21, 0x3018, 0x3BF7));
  CHECK(g_tmr_oam[20].x == 0xDC && g_tmr_oam[20].y == 0x30 && g_tmr_oam[21].x == 0xDC);
  CHECK(!TmrTagged(22, 0, 0) && !TmrTagged(19, 0x3010, 0x3BF8));
  CHECK(!TmrTagged(20, 0x3011, 0x3BF8) && !TmrTagged(20, 0x3010, 0x3BF9));  /* another sprite at the index */
  uint8_t *o2 = g_ram + 0x370 + 40 * 4;
  o2[0] = 0x10; o2[1] = 0x30; o2[2] = 0xF8; o2[3] = 0x3B;
  PspRenderer_TimerOam(40, 1, 0xDC, 0x30);  /* a second copy in the same rebuild */
  CHECK(TmrTagged(20, 0x3010, 0x3BF8) && TmrTagged(21, 0x3018, 0x3BF7) && TmrTagged(40, 0x3010, 0x3BF8));
  PspRenderer_DoorSnapOamRebuilt();  /* a rebuild that does not draw the timer: every note ends, so no later sprite can match an old one */
  CHECK(!TmrTagged(20, 0x3010, 0x3BF8) && !TmrTagged(21, 0x3018, 0x3BF7) && !TmrTagged(40, 0x3010, 0x3BF8));
  PspRenderer_TimerOam(126, 4, 0x80, 0x80);  /* indices wrap inside the 128 entries, never beyond */
  CHECK(g_tmr_oam[126].on && g_tmr_oam[127].on && g_tmr_oam[0].on && g_tmr_oam[1].on && !g_tmr_oam[2].on);

  /* TmrPlace: the box of the timer at the start is centred where the scaled centre is, at rest its top right corner is where the scaled
   * corner is; between, it moves one way only (the game: +$E0 / -$C1 in 1/256 pixel per frame) and stays inside the gameplay rectangle */
  for (int srow0 = 0; srow0 <= 32; srow0 += 32) {
    int sx, sy;
    float ex, ey;
    TmrPlace(kTmrStartX, kTmrStartY, srow0, &sx, &sy);
    Expect(kTmrStartX, kTmrStartY, srow0, 0, 0, &ex, &ey);
    CHECK(sx >= (int)(ex - 0.01f) && sx <= (int)(ex + 1.0f) && sy >= (int)(ey - 0.01f) && sy <= (int)(ey + 1.0f));
    if (srow0 == 32)
      CHECK(sx == 208 && sy == 118);
    TmrPlace(kTmrRestX, kTmrRestY, srow0, &sx, &sy);
    Expect(kTmrRestX, kTmrRestY, srow0, 1, 1, &ex, &ey);
    CHECK(sx >= (int)(ex - 0.01f) && sx <= (int)(ex + 1.0f) && sy >= (int)(ey - 0.01f) && sy <= (int)(ey + 1.0f));
    if (srow0 == 32)
      CHECK(sx == 350 && sy == 1);
    int lx = -1000, ly = 1000;
    TmrPlace(kTmrStartX, kTmrStartY, srow0, &sx, &sy);
    lx = sx, ly = sy;
    for (int x = 0x8000, y = 0x8000; x < 0xDC00 || y > 0x3000; x += 224, y -= 193) {
      TmrPlace((x < 0xDC00 ? x : 0xDC00) >> 8, (y > 0x3000 ? y : 0x3000) >> 8, srow0, &sx, &sy);
      CHECK(sx >= lx && sy <= ly);
      CHECK(sx >= kCompX && sx + kTmrBoxW <= kCompX + kCompW && sy >= kCompY && sy + kTmrBoxH <= kCompY + kCompH);
      lx = sx, ly = sy;
    }
  }

  /* DrawTimerOverlay: every tile an 8x8 quad of PSP pixels at its place in the box, one texel per pixel, point sampled; the same box
   * whatever the door slide does; state restored */
  static const ComposeSrc src = {g_atlas4, 3, 256, 224, 256};
  for (int srow0 = 0; srow0 <= 32; srow0 += 32) {
    int bsx, bsy, vx[256], vy[256];
    TmrPlace(0xDC, 0x30, srow0, &bsx, &bsy);
    for (int pass = 0; pass < 3; pass++) {  /* ordinary frame; a slide's fresh frame; a held frame of the slide */
      g_ds_state = pass == 0 ? kDsIdle : pass == 1 ? kDsArmed : kDsPlay;
      g_ds_frames = 0;
      Setup(0xDC, 0x30, pass == 2 ? 0 : 1); TmrBeginFrame();
      Fin(); TmrHeldRestore();
      CHECK(g_tmr_nq == 17);
      g_pool_n = 0; g_draws = 0; g_filter = GU_LINEAR; g_blend = 0; g_color = 0xffffffffu;
      for (int p = 0; p < 16; p++)
        g_clutobj[kClutBright][5][p] = 0xff000000u | (uint32_t)(p * 0x111111);
      DrawTimerOverlay(&src, srow0);
      CHECK(g_draws == 1 && g_dn == 34);
      CHECK(g_filter_at_draw == GU_NEAREST && g_blend_at_draw == 1 && g_color_at_draw == 0xffffffffu && g_clut0_at_draw == 0);
      CHECK(g_filter == GU_LINEAR && g_blend == 0 && g_color == 0xffffffffu);  /* restored */
      for (int i = 0; i < 17; i++) {
        const TileVert *a = &g_dv[2 * i], *b = &g_dv[2 * i + 1];
        const TmrQuad *q = &g_tmr_q[i];
        CHECK(b->x - a->x == 8 && b->y - a->y == 8);                       /* native: 8x8 PSP pixels, no scene scale */
        CHECK(a->x == bsx + q->bx && a->y == bsy + q->by);                 /* at its place in the box */
        const float du = (b->u - a->u) / 8.0f, dv = (b->v - a->v) / 8.0f;  /* texels per pixel */
        CHECK(du == ((q->flip & 1) ? -1.0f : 1.0f) && dv == ((q->flip & 2) ? -1.0f : 1.0f));
        const float u0 = a->u + g_uvh[0] * du, v0 = a->v + g_uvh[1] * dv;  /* the first pixel samples a texel centre of the tile */
        const float cu = (float)((q->pt & 31) * 8) + ((q->flip & 1) ? 7.5f : 0.5f), cv = (float)((q->pt >> 5) * 8) + ((q->flip & 2) ? 7.5f : 0.5f);
        CHECK(u0 == cu && v0 == cv);
        vx[i] = a->x, vy[i] = a->y;
      }
      int minx = 9999, miny = 9999, maxx = -9999, maxy = -9999;
      for (int i = 0; i < 17; i++) {
        minx = vx[i] < minx ? vx[i] : minx; miny = vy[i] < miny ? vy[i] : miny;
        maxx = vx[i] + 8 > maxx ? vx[i] + 8 : maxx; maxy = vy[i] + 8 > maxy ? vy[i] + 8 : maxy;
      }
      CHECK(minx == bsx && miny == bsy && maxx - minx == kTmrBoxW && maxy - miny == kTmrBoxH);  /* 64x24, the same box in every pass */
    }
  }
  g_ds_state = kDsIdle;
  /* brightness is the scene's own, as a colour modulation */
  Setup(0xDC, 0x30, 1); for (int r = 0; r < 256; r++) g_lines[r].brightness = 7; TmrBeginFrame(); Fin();
  { static const ComposeSrc s7 = {g_atlas4, 3, 256, 224, 256}; g_pool_n = 0; DrawTimerOverlay(&s7, 32); CHECK(g_tmr_bright == 7 && g_color_at_draw == 0xff777777u); }
  /* the layout follows the frame: the same timer is in another place when the picture is composed from row 0 */
  { int a, b, c, d; TmrPlace(0x80, 0x80, 32, &a, &b); TmrPlace(0x80, 0x80, 0, &c, &d); CHECK(a == c && b != d); }

  if (fails) { printf("%d failures\n", fails); return 1; }
  printf("OK (timer overlay: all or nothing, plain rows only, the timer's own sprites, note lifetime, native size, placement)\n");
  return 0;
}
