#pragma once

#include <stdbool.h>
#include <stdint.h>

struct RendererFuncs;
struct Ppu;

void PspRenderer_Create(struct RendererFuncs *funcs);

// The 256x240 8888 frame (pitch 1024) the renderer displays; the software PPU draws into it directly.
uint8_t *PspRenderer_FrameBuffer(void);

// Called from ppu_runLine() (through g_ppu_line_hook) before each visible line is rendered. Only active while the GE path is enabled.
void PspRenderer_CaptureLine(const struct Ppu *ppu, int line);

// Optional GE effects (compile time, off by default). SM_PSP_GE_GLOW: selective glow (psp_renderer.c). SM_PSP_GE_HAZE_LIGHT: the
// Ceres haze colour gradient is replaced by GE point lights (sm_88.c writes no gradient, the renderer lights the picture).
#ifndef SM_PSP_GE_GLOW
#define SM_PSP_GE_GLOW 0
#endif
#ifndef SM_PSP_GE_HAZE_LIGHT
#define SM_PSP_GE_HAZE_LIGHT 0
#endif
// The title screen's and the game over screen's gradients are replaced by the same light, in this channel mask: 0x80 blue (as Ceres), 0xC0
// green + blue (the colour the game's own gradients added), 0x20 red.
#ifndef SM_PSP_GE_HAZE_MENU_MASK
#define SM_PSP_GE_HAZE_MENU_MASK 0xC0
#endif

// Glow emitters: a box in picture pixels (the 256 x 224 scene; x1 / y1 exclusive).
typedef struct PspGlowBox { int16_t x0, y0, x1, y1; } PspGlowBox;
// Glow classes (src/psp/psp_glow_classes.h): PSP_GLOW_<NAME>, one per GLOW_CLASS line.
enum PspGlowClass {
#define GLOW_CLASS(id, kind, thresh, gain) PSP_GLOW_##id,
#include "src/psp/psp_glow_classes.h"
#undef GLOW_CLASS
  PSP_GLOW_CLASS_COUNT
};
// sm_84.c: boxes (picture pixels) of the door caps in view: coloured / opening-blue door PLMs by their current draw instruction, and the
// closed blue caps in the level data (type 0xC, BTS 0x40..0x43, with their 0xD / 0x5 continuation blocks). classes[i] = the box's glow
// class: PSP_GLOW_DOOR_RED / PSP_GLOW_DOOR_LIGHT (green, yellow) / PSP_GLOW_DOOR_BLUE (also the blue flash frames). None in Ceres Station. At
// most max; returns how many.
int PspGlow_DoorBoxes(PspGlowBox *out, uint8_t *classes, int max);
// sm_84.c: boxes of the whitelist's things in view (src/psp/psp_glow_list.h): out[i], classes[i] = the entry's glow class.
int PspGlow_ListBoxes(PspGlowBox *out, uint8_t *classes, int max);
// sm_84.c: a crystal flash (the power bomb's HDMA objects are up, no power bomb placed): its inside glows less than a power bomb's (PSP_GLOW_BLAST_CRYSTAL).
bool PspGlow_CrystalFlashOn(void);
bool PspGlow_CeresDoorMeltOn(void);  // sm_a6.c: true while the escape's Ceres door runs CeresDoor_Func_7 (melted: its beacon palette pulse runs again)
bool PspGlow_CeresDoorHotOn(void);  // sm_a6.c: true only while CeresDoor's hot-colour palette animation is active
void PspGlow_CeresDoorLog(void);  // sm_a6.c: logs each Ceres door enemy (parameter, function, properties); diagnostics only (SM_PSP_LOG)
bool PspGlow_BlastLightDone(void);    // the power bomb's after-glow has faded to black (its window is still up)
bool PspGlow_BlastRoutineOn(void);  // the power bomb / crystal flash routine is running: only the blast glows (the rest returns after it)
// sm_84.c: Mode 7 emitters of the whitelist (psp_glow_list.h, GLOW_M7_RECT_COLOURS): only the pixels of the picture that show a rectangle of the
// Mode 7 plane (plane pixels, x1 / y1 exclusive) AND have a colour index lo..hi (inclusive) glow. box: where the rectangle can be in the picture
// (picture pixels); cls: the glow class (a GLOW_K_ALL one). At most max; returns how many.
typedef struct PspGlowM7Mask { PspGlowBox box; int16_t px0, py0, px1, py1; uint8_t lo, hi, cls; } PspGlowM7Mask;
int PspGlow_ListM7Masks(PspGlowM7Mask *out, int max);
// sm_84.c: the title screen's Mode 7 emitters: the baby metroid's tube light (palette FX object $8D:E1A0, BG colours $2A..$2D), glowing like the Ceres Station beacon. Only while that palette FX object is alive. One mask per piece of each group of the plane's tiles holding those colours (PspRenderer_M7ColourGroups), a group whose box is larger than PSP_GLOW_M7_MASK_DIM split recursively; at most max, returns how many.
int PspGlow_ListTitleM7Masks(PspGlowM7Mask *out, int max);
// sm_84.c: the intro gunship's white engine flicker (palette FX $8D:E1A8). Only Mode 7 pixels using BG colour index $5F emit. Used in both the Ceres approach and flight-to-Zebes scenes.
int PspGlow_ListGunshipM7Masks(PspGlowM7Mask *out, int max);
// psp_renderer.c: the Mode 7 plane's tiles (VRAM words 0..0x3FFF: tile map in the low bytes, tile pixels in the high bytes) that hold a pixel
// of colour index lo..hi, as one box in plane pixels (x1 / y1 exclusive). Rescanned every 64 frames and when the room changes. false: none.
bool PspRenderer_M7ColourRect(unsigned lo, unsigned hi, int *x0, int *y0, int *x1, int *y1);
// The separate groups of tiles of the Mode 7 plane that hold a pixel of colour index lo..hi (a range of at most 8): bounds in plane pixels (8-aligned,
// x1 / y1 exclusive), pixel count, and how many different indices of the range the group uses. Largest first; at most max (and 8); returns how many.
typedef struct PspM7Group { int16_t x0, y0, x1, y1; uint16_t px; uint8_t kinds; } PspM7Group;
int PspRenderer_M7ColourGroups(unsigned lo, unsigned hi, PspM7Group *out, int max);
// Force the cached Mode 7 colour groups to be rebuilt after the plane is replaced.
void PspRenderer_InvalidateM7ColourGroups(void);
// The texture of a Mode 7 emitter's mask is this many texels square: a mask whose box in the picture (picture pixels) is larger does not fit.
enum { PSP_GLOW_M7_MASK_DIM = 128 };
// Glow sprite rules (psp_glow_list.h, GLOW_SPRITE / GLOW_ENEMY_SPRITE): an OAM entry glows if its OBJ palette is `pal` (8 = any) and the
// OAM tile number of its first tile (0..511, name table bit 8 included) is in tile_lo..tile_hi; then only the palette colours whose
// bit is set in `mask` (bit n: colour n) glow, as glow class `cls`.
typedef struct PspGlowSprRule { uint16_t tile_lo, tile_hi, mask; uint8_t pal, cls; } PspGlowSprRule;
// sm_91.c: Samus's palette is a special one this frame (speed boosting, screw attack, shine, shinespark, crystal flash). The abilities' glow
// (GLOW_SAMUS_SPECIAL) is on while it is.
void PspRenderer_SamusSpecialPalette(void);
bool PspRenderer_SamusSpecialActive(void);
// sm_84.c: the rules in force now: the fixed ones, and those of the whitelisted enemy species in the room (each enemy's own palette and
// first tile). At most max; returns how many.
int PspGlow_SpriteRules(PspGlowSprRule *out, int max);
// sm_84.c: the whitelist's entry (GLOW_EPROJ) for the enemy projectile with this id (its bank $86 definition, eproj_id): its colour mask and glow class.
bool PspGlow_EprojRule(uint16_t id, uint16_t *cols, uint8_t *cls);
// sm_a0.c: whitelist rule for an enemy instance whose OAM is being drawn.
bool PspGlow_EnemyOamRule(uint16_t id, uint16_t parameter_1, uint16_t *cols, uint8_t *cls);
// sm_86.c DrawEprojs: the projectile `id` has just written the n OAM entries from first (0..127, wrapping) of the shadow OAM. If the whitelist has it, they
// are the sprites that glow for it (a note per entry: its index and words, for the frame that is drawn from this OAM).
void PspRenderer_GlowEproj(unsigned id, unsigned first, unsigned n);
// Tag the exact OAM entries written by a selected enemy instance.
// The renderer matches their OAM words, allowing shared enemy graphics
// to have instance-specific glow.
void PspRenderer_GlowEnemyOam(unsigned first, unsigned n, uint16_t cols, uint8_t cls);
// sm_88.c, every frame the Ceres haze object runs: fade level 0..16 and colour channel (0x80 blue, 0x20 red) of the haze.
void PspRenderer_SetHazeLight(unsigned level, unsigned mask);
// the blue light (mask 80h) with a red share (0..256) of its colour: Ceres Ridley's room, the blue light handing over to the red alarm light
void PspRenderer_SetHazeLightMix(unsigned level, unsigned red);
// The title screen's and the game over screen's light: level 0..16; SM_PSP_GE_HAZE_MENU_GAIN. It opens at its level at once (the screen's own
// transition brings it in, and the screen brightness dims it), then follows the level, eased (the title zoom starts at 0 and rises).
void PspRenderer_SetMenuLight(unsigned level, unsigned mask);
// The next SetMenuLight opens anew (the title screen reached by a jump, not by its zoom).
void PspRenderer_ResetMenuLight(void);
// sm_88.c / sm_89.c (PSP_GE_FOG): the room has the fog the renderer draws instead of the game's BG3 clouds: kind 1 = FX type fog, 2 =
// Bomb Torizo's haze. x, y = the layer 1 scroll (the fog drifts on its own clock: no counter of the game's, which wraps). bottom = the
// picture row of the room's bottom edge (kind 2: the haze clings to it and thins upward). Set every frame the effect's object runs;
// cleared when a room's FX load.
void PspRenderer_SetFog(unsigned kind, int x, int y, int bottom);
void PspRenderer_ClearFog(void);
// After SetFog, every frame, from the room's code: true = the fog's reason to be has ended (a boss is dead, a door is open). It fades out;
// the first call after a room's FX load sets the strength at once, so a room entered after the event has no fog and no fade.
void PspRenderer_SetFogFade(bool gone);

// Cycle at runtime: software PPU blit -> GE (with tint) -> GE without tint -> software.
void PspRenderer_ToggleGe(void);
bool PspRenderer_GeActive(void);

// After suspend/resume: VRAM atlases are rebuilt and the next frames are drawn by the software PPU.
void PspRenderer_Resume(void);

// Post-composition mosaic over the complete PSP frame (GE only). Size 1 disables it, 16 is the maximum.
void PspRenderer_SetMosaicTransition(unsigned size);
unsigned PspRenderer_GetMosaicTransition(void);

// Gameplay-only room transition (doors, not elevators). Direction = door_direction & 3: 0 right, 1 left, 2 down, 3 up.
// Live old room (drawn with the palette it had before the fade-out) -> frozen last frame -> the frozen frame follows the
// game camera off screen while the new room (target palette) is revealed -> normal rendering. No-ops unless
// SM_PSP_DOOR_GE and the GE path are active; the game logic is identical either way.
void PspRenderer_BeginDoorTransition(void);                                   // door hit: start following the old room
void PspRenderer_DoorTransitionFreeze(void);                                  // fade-out done: keep the last drawn frame
void PspRenderer_DoorTransitionRef(uint16_t layer1_x, uint16_t layer1_y, unsigned direction);  // camera at the start of the scroll
void PspRenderer_DoorTransitionArm(const uint16_t *dest_palettes);          // new room's tiles + palettes are loaded
void PspRenderer_DoorTransitionCamera(uint16_t layer1_x, uint16_t layer1_y);  // after every scroll step
void PspRenderer_EndDoorTransition(void);                                     // fade-in done: release everything
bool PspRenderer_DoorTransitionActive(void);                                  // Begin..End: a GE transition owns the screen
bool PspRenderer_DoorTransitionArmed(void);                                   // new room is on screen under the sliding old room

// Instant door transition (SM_PSP_DOOR_SNAP / PSP_DOOR_SNAP=1): the game loads the destination room within one frame while the GE
// slides frozen snapshots of the old and the new room. All calls are no-ops (Ready/Hold return false) when it is compiled out.
void PspRenderer_DoorSnapArm(unsigned direction);                                  // door hit (game_state 9, normal door): snapshot this frame as the old room
bool PspRenderer_DoorSnapReady(void);                                // the old snapshot exists: the game may load the room instantly
void PspRenderer_DoorSnapAbort(void);                                // no snapshot / no instant load: drop everything, the game's own transition runs
bool PspRenderer_DoorSnapCanArm(void);                               // DoorSnapArm would take the snapshot this frame (the game then keeps Samus out of it)
void PspRenderer_DoorSnapBegin(unsigned direction, int align_px, int steps);  // room loaded: direction = door_direction & 3, align_px = old camera's distance to a 256 boundary across the door, steps = slide length (DsStepsForSpeed)
bool PspRenderer_DoorSnapHold(void);                                 // once per game frame: true = hold the game logic (the slide is running)
// sm_80.c DrawTimer: it has just written the n OAM entries from first (0..127) of the shadow OAM (the escape timer, drawn at the position
// x, y: the high bytes of timer_x_pos, timer_y_pos). The GE renderer keeps exactly these sprites out of the scene and draws them over the
// picture at their native size (also during a door slide). Presentation only.
void PspRenderer_TimerOam(unsigned first, unsigned n, unsigned x, unsigned y);
// sm_80.c ClearOamExt: the game starts rebuilding the OAM, so the notes above end here.
void PspRenderer_DoorSnapOamRebuilt(void);

enum PspButtonIcon {
  PSP_BUTTON_ICON_CIRCLE,
  PSP_BUTTON_ICON_CROSS,
  PSP_BUTTON_ICON_SQUARE,
  PSP_BUTTON_ICON_TRIANGLE,
  PSP_BUTTON_ICON_L,
  PSP_BUTTON_ICON_R,
  PSP_BUTTON_ICON_SELECT,
  PSP_BUTTON_ICON_DPAD_UD,
  PSP_BUTTON_ICON_DPAD_LR,
  PSP_BUTTON_ICON_DPAD_LRUD,
};

enum PspButtonIconEffect {
  PSP_BUTTON_ICON_EFFECT_NONE = 0,
  PSP_BUTTON_ICON_EFFECT_CLIP_BG2_WINDOW = 1,
};

// Button overlays use 256x224 source-frame coordinates.
void PspRenderer_SetButtonIcon(unsigned slot, enum PspButtonIcon icon,
                               int x, int y, int w, int h);
void PspRenderer_SetButtonIconEx(unsigned slot, enum PspButtonIcon icon,
                                 int x, int y, int w, int h,
                                 unsigned effects);
void PspRenderer_ClearButtonIcon(unsigned slot);
void PspRenderer_ClearButtonIcons(void);

// Native message overlay (final composition layer, both render paths). id: ROM message index 1-29.
void PspRenderer_SetMessageBox(unsigned id, unsigned selection);  /* selection: 0 = YES, 2 = NO */
void PspRenderer_SetMessageBoxSelection(unsigned selection);
void PspRenderer_SetMessageButton(int icon, const char *label);   /* icon: enum PspButtonIcon, -1 = show label */
void PspRenderer_SetMessageFade(unsigned fade);                   /* 0-255 */
void PspRenderer_SetMessageDimHold(bool hold);
void PspRenderer_ClearMessageBox(void);
