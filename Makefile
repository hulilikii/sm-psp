.DEFAULT_GOAL := all

TARGET := smpsp

PSPSDK := $(shell psp-config --pspsdk-path)

SRCS := $(filter-out src/opengl.c,$(wildcard src/*.c src/snes/*.c))
SRCS += src/psp/psp_renderer.c
SRCS += src/psp/psp_input.c

# Logging and profiling. PSP_LOG_FLUSH_FRAMES is how often the buffered log is written to the memory stick; 0 flushes every line (survives a crash, but every write stalls the frame).
PSP_LOG ?= 0
PSP_LOG_FLUSH_FRAMES ?= 1800
# PSP_GE_STRIPS=1 draws large 2D rectangles as 64-pixel-wide vertical strips (a PPSSPP docs suggestion). no gain, slightly more CPU, so it is off by default.
PSP_GE_STRIPS ?= 0
# How software frames reach the screen: -1 measures both paths at run time and keeps the faster one (logged), 0 = CPU conversion to a 565 VRAM texture, 1 = GE copies the 8888 frame to VRAM and samples it there.
# Default 1 (measured 4.1 ms vs 5.7 ms). -1 times its calibration with the log clock, so it needs PSP_LOG=1.
PSP_SW_PATH ?= 1
# PSP_GE_WIN=1 draws frames with window-1 masks (BG1-3, OBJ) on the GE, checked against software at run time. 0: they stay in software.
PSP_GE_WIN ?= 1
# PSP_VTX_POOL=1: big vertex buffers are built in a cached pool and written back once. 0: inside the display list.
# Gate 5f hardware A/B: the pool was ~20% slower per vertex (0.45 vs 0.37 us), so it is off by default.
# PSP_GE_SMOOTH_TINT=1 (experimental, off by default, not verified on hardware) smooths GE fixed-colour tint changes (HDMA colour
# bands) vertically: an 8x256 dithered strip texture, built every tint frame from the per-row fixed colour and kept in its own
# VRAM region, is added/subtracted instead of constant-colour rectangles. Colour-window clipped tints use the same strip, drawn
# as textured sprites over the window spans. 0 keeps the original constant-colour tint rectangles for every frame.
PSP_GE_SMOOTH_TINT ?= 0
# PSP_GE_GLOW=1 (experimental, not verified on hardware; off by default, so the original picture is the default): light spreads from
# selected parts of the picture only. GE only: the emitters (PSP_GE_GLOW_SRC, mask: 1 = sprites, redrawn where they are visible; 2 = door
# caps; 4 = lava / acid, rain lightning and Wrecked Ship BG lamps; 8 = the power bomb / crystal flash / Mother Brain beam shapes) are drawn into a scratch image, then a half-resolution bright pass
# (threshold PSP_GE_GLOW_THRESH, 0..254 per channel), two blur stages and screen-blend passes in the composition list, scissored to the
# emitters; about 86 KB of eDRAM. PSP_GE_GLOW_GAIN: percent, 1..400 (both are the defaults of the classes in src/psp/psp_glow_classes.h, which set them per thing: sprites, each kind of door, shutters, ...). PSP_GE_GLOW_CORE: percent of the half-resolution emitter image
# added back at screen resolution (0 = off). Only in main gameplay: no glow in the pause screens, the intro or menus. Works with
# PSP_ASYNC=0, 1 and 2.
# PSP_GE_HAZE_LIGHT=1 (experimental, off by default): the Ceres haze colour gradient is not written by the game; the composition list
# draws the same gradient (the game's intensity and reach) as one smooth GE ramp instead (blue; red and ebbing like an alarm beacon after
# Ridley, PSP_GE_HAZE_PULSE = frames per cycle), dithered, PSP_GE_HAZE_GLOW percent of it also through the glow chain (needs PSP_GE_GLOW=1; 0 by
# default: the chain carries it in a few 8-bit levels, which bands the ramp).
# PSP_GE_GLOW_SAT (0..255): how coloured a palette entry must be to glow as a light (src/psp/psp_glow_list.h, GLOW_LIGHTS).
# PSP_GE_DITHER (0..100): strength of the GE's ordered dither on the haze light, percent of one 5-bit step (0 = off; lower = less visible
# pattern, more banding). PSP_GE_GLOW_DITHER=1 also dithers the glow add: off by default, as the GE dithers every pixel it draws, so it
# left a visible dithered box around the emitters.
# PSP_GE_FOG=1: the fog rooms (FX type fog) and Bomb Torizo's haze get a GE-drawn two-layer cloud overlay (PSP_GE_FOG_ALPHA percent at its
# densest) instead of the game's BG3 clouds, which are hidden there (a presentation change only; software-PPU frames then show no fog).
# Frames drawn by the software PPU show no haze with it. PSP_GE_HAZE_LIGHT_GAIN: percent of the default strength.
PSP_GE_GLOW ?= 1
PSP_GE_GLOW_THRESH ?= 144
PSP_GE_GLOW_GAIN ?= 175
PSP_GE_GLOW_SRC ?= 15
PSP_GE_HAZE_LIGHT ?= 1
PSP_GE_HAZE_LIGHT_GAIN ?= 100
PSP_GE_HAZE_GLOW ?= 0
PSP_GE_GLOW_CORE ?= 35
PSP_GE_GLOW_SAT ?= 72
PSP_GE_HAZE_PULSE ?= 106
PSP_GE_DITHER ?= 50
PSP_GE_GLOW_DITHER ?= 0
PSP_GE_FOG ?= 1
PSP_GE_FOG_ALPHA ?= 45
PSP_VTX_POOL ?= 0
# PSP_TRIPLE=1: three frame buffers. Below 60 fps the vblank wait is skipped, so the next frame must not draw into the buffer still on screen. 0: libgu double buffering.
PSP_TRIPLE ?= 1
# PSP_PROBES=1: per-line diagnostic probes (window, mode 7, flicker) in log builds. They cost CPU and skew the profile.
PSP_PROBES ?= 0
# PSP_VRAM_DIRTY=1: copy only the VRAM pages written since the last frame. 0: copy all 64 KB.
PSP_VRAM_DIRTY ?= 1
# PSP_CAP_REUSE=1: a line whose PPU registers equal the previous line's copies that line's snapshot (BG scroll and CGRAM 0 are re-read). Log builds recheck every 16th frame. 0: capture every line in full.
PSP_CAP_REUSE ?= 1
# PSP_VTX16=1: BG and sprite quads use a 10-byte vertex with 16-bit texture coordinates (Gate 5h-c). 0: the 16-byte float vertex.
PSP_VTX16 ?= 1
# PSP_STATS=1: Gate 5i-a statistics (quads, runs, cache probes per layer) in the log. Log builds only; costs about 0.1-0.2 ms per frame, 0 removes it.
PSP_STATS ?= 1
# PSP_CAP_WIN=1: window edge writes ($2126-$2129) no longer count as register changes in ppu_write; a line whose only change is the edges re-derives just its window fields (Gate 5k). 0: they force a full capture, as before.
PSP_CAP_WIN ?= 1
# PSP_BENCH=1: Gate 5i-b boot-time micro-benchmark of layer-image strips, about 1 s at boot (log builds only). Done: off by default.
PSP_BENCH ?= 0
# PSP_BENCH_M7=1: Gate 5r-a boot-time benchmark of GE-native mode 7 rotation (row strips from a 1024x1024 plane), about 3 s at boot (log builds only). Off by default.
PSP_BENCH_M7 ?= 0
# PSP_BENCH_COMPOSE=1: boot-time GE timing of the pieces of the composition pass (clear, copy, bilinear / nearest sprite, strips), about 1 s at boot (log builds only). Off by default.
PSP_BENCH_COMPOSE ?= 0
# PSP_MOS_GE=1: Gate 5s: the mosaic source image is rendered by the GE (no CPU pixels). 0: previous CPU-built image (MosBuild).
PSP_MOS_GE ?= 1
# PSP_DOOR_GE=1 enables the experimental GE door transition.
# 0 preserves the original SNES palette-fade transition.
PSP_DOOR_GE ?= 0
# PSP_DOOR_SNAP=1: instant door transition. The game state jumps to the destination room within one frame (the states of
# door_speedup.asm run back to back, using the game's own room loader) while the GE slides two frozen snapshots (old room,
# new room) with the default eased, diagonal door motion; game logic is held for the slide. Works with PSP_ASYNC=0, 1 and 2 and
# with PSP_GE_GLOW (no glow while the game is in a door state) and uses the two
# layer image slots (no extra eDRAM). Falls back to the normal transition when a snapshot cannot be taken. 0 = unchanged.
PSP_DOOR_SNAP ?= 1
# PSP_LAYER_IMG: BG2/BG3 layers split into many scroll runs are drawn from a cached 8 bit image (one strip per run).
# 0: tile quads. 1: Gate 5l (32x32 / 64x32 maps). 2: also 32x64 maps (Gate 5m). 3: also skip the image scan when no VRAM page of the map or tiles was written (Gate 5m).
PSP_LAYER_IMG ?= 3
# PSP_TILE_GEN=1: EnsureTile skips the hash of a tile whose VRAM page generation is unchanged since its last hash. 0: hash every tile as before.
PSP_TILE_GEN ?= 0
# PSP_ASYNC=1 or 2: a GE frame is queued by Present() and completed (GE wait, vblank pacing, flip) at the next EndDraw, so the game logic overlaps GE drawing. Costs display latency when the frame was already vsync-bound. 1: scene list and compose list (own 256 KB list) queued back to back. 2: scene and compose commands in ONE list (no second list, no extra RAM). Both check a completion marker before each flip. 0: wait for the GE in the same frame.
PSP_ASYNC ?= 2
# PSP_VERIFY_GAP: while the GE draws without the software PPU, the first frames of each GE feature are still drawn by both and compared (a 25-65 ms frame each, 24 for the Mode 7 block path). At most one such frame per this many frames; 0 = every other frame as before. Coverage is unchanged, it just takes longer.
PSP_VERIFY_GAP ?= 12
# PSP_VERIFY: 1 (default) = the verification passes above and the periodic audit run as before. 0 = play build: no frame is drawn by both PPUs or compared, so no ~90-120 ms verification frames and async frames are never forced synchronous. Static fallback reasons still apply; use a PSP_VERIFY=1 build to test new GE paths.
PSP_VERIFY ?= 0
# PSP_M7_REUSE=1 (Gate 5t): a mode 7 image row whose matrix/flags are unchanged since it was built and whose plane (VRAM pages 0-63) was not written keeps its pixels (exact; log builds re-render every 16th reusing frame and compare). 0: every row is rendered every frame.
PSP_M7_REUSE ?= 1
# PSP_SWIZZLE (Gate 5u) is a bit mask: 1 = swizzle the BG/OBJ tile atlases, 2 = swizzle the mode 7 tile atlas. 0 = linear (default until A/B timed on hardware).
PSP_SWIZZLE ?= 0
# PSP_M7_PROBE=1 (log builds, diagnostic): times every 4th mode 7 row twice (cold, then warm) to split cache-miss time from instruction time. Costs about 25% extra on probed rows; leave 0 for timing runs.
PSP_M7_PROBE ?= 0
# PSP_M7_ROW4=1 (Gate 5v): the mode 7 image row loop renders four pixels per step (exact; tools/test_m7_row4.sh). 0: one pixel per step.
PSP_M7_ROW4 ?= 1
# PSP_M7_BLK=1 (Gate 5w, experimental): mode 7 frames with one matrix, no flips/fill/mosaic whose block windows fit are drawn from a swizzled 1 MB plane with one bind per 64x16 block instead of the CPU image (hardware bench: 2-3 ms GE vs 9-11 ms CPU at 222 MHz). Log builds check the first 24 frames against the software PPU. 0 (default): CPU image only, none of the code is built.
PSP_M7_BLK ?= 1
ifeq ($(PSP_LOG),1)
SRCS += src/psp/psp_log.c
endif

# Audio. PSP_AUDIO=1 plays SPC/DSP audio on the CPU; PSP_AUDIO_ME=1 moves SPC+DSP to the Media Engine as
# one MIST task per audio block (needs psp-media-engine-mist and psp-media-engine-custom-core (me-core-mapper)
# installed, and a CFW: MIST loads a kernel helper PRX. Without it the game falls back to CPU audio).
PSP_AUDIO ?= 1
PSP_AUDIO_ME ?= 1
ifeq ($(PSP_AUDIO_ME),1)
override PSP_AUDIO := 1
SRCS += src/psp/psp_audio_me.c
endif

ifeq ($(PSP_AUDIO),1)
SRCS += src/psp/psp_audio_msu.c
endif

# ME audio statistics in the log. Only takes effect with PSP_LOG=1 and PSP_AUDIO_ME=1.
PSP_ME_LOG ?= 1
ifeq ($(PSP_LOG)$(PSP_AUDIO_ME)$(PSP_ME_LOG),111)
ME_LOG_ON := 1
else
ME_LOG_ON := 0
endif

OBJS := $(SRCS:%.c=%.o)
OBJS += src/psp/psp_message_assets.o

CFLAGS := -O2 -G0 -fno-strict-aliasing -Ibuild/generated -I.
CFLAGS += -DSYSTEM_VOLUME_MIXER_AVAILABLE=0
CFLAGS += -DSM_PSP_LOG=$(PSP_LOG) -DSM_PSP_LOG_FLUSH_FRAMES=$(PSP_LOG_FLUSH_FRAMES)
CFLAGS += -DSM_PSP_GE_STRIPS=$(PSP_GE_STRIPS) -DSM_PSP_SW_PATH=$(PSP_SW_PATH) -DSM_PSP_GE_WIN=$(PSP_GE_WIN)
CFLAGS += -DSM_PSP_GE_GLOW=$(PSP_GE_GLOW) -DSM_PSP_GE_GLOW_THRESH=$(PSP_GE_GLOW_THRESH) -DSM_PSP_GE_GLOW_GAIN=$(PSP_GE_GLOW_GAIN) -DSM_PSP_GE_GLOW_SRC=$(PSP_GE_GLOW_SRC) -DSM_PSP_GE_HAZE_LIGHT=$(PSP_GE_HAZE_LIGHT) -DSM_PSP_GE_HAZE_LIGHT_GAIN=$(PSP_GE_HAZE_LIGHT_GAIN) -DSM_PSP_GE_HAZE_GLOW=$(PSP_GE_HAZE_GLOW) -DSM_PSP_GE_GLOW_CORE=$(PSP_GE_GLOW_CORE) -DSM_PSP_GE_GLOW_SAT=$(PSP_GE_GLOW_SAT) -DSM_PSP_GE_HAZE_PULSE_FRAMES=$(PSP_GE_HAZE_PULSE) -DSM_PSP_GE_DITHER=$(PSP_GE_DITHER) -DSM_PSP_GE_GLOW_DITHER=$(PSP_GE_GLOW_DITHER) -DSM_PSP_GE_FOG=$(PSP_GE_FOG) -DSM_PSP_GE_FOG_ALPHA=$(PSP_GE_FOG_ALPHA)
CFLAGS += -DSM_PSP_GE_SMOOTH_TINT=$(PSP_GE_SMOOTH_TINT)
CFLAGS += -DSM_PSP_VTX_POOL=$(PSP_VTX_POOL)
CFLAGS += -DSM_PSP_TRIPLE=$(PSP_TRIPLE)
CFLAGS += -DSM_PSP_PROBES=$(PSP_PROBES) -DSM_PSP_VRAM_DIRTY=$(PSP_VRAM_DIRTY)
CFLAGS += -DSM_PSP_CAP_REUSE=$(PSP_CAP_REUSE)
CFLAGS += -DSM_PSP_VTX16=$(PSP_VTX16)
CFLAGS += -DSM_PSP_STATS=$(PSP_STATS)
CFLAGS += -DSM_PSP_CAP_WIN=$(PSP_CAP_WIN) -DSM_PSP_BENCH=$(PSP_BENCH)
CFLAGS += -DSM_PSP_BENCH_M7=$(PSP_BENCH_M7) -DSM_PSP_BENCH_COMPOSE=$(PSP_BENCH_COMPOSE)
CFLAGS += -DSM_PSP_M7_REUSE=$(PSP_M7_REUSE) -DSM_PSP_SWIZZLE=$(PSP_SWIZZLE) -DSM_PSP_M7_PROBE=$(PSP_M7_PROBE) -DSM_PSP_M7_ROW4=$(PSP_M7_ROW4) -DSM_PSP_M7_BLK=$(PSP_M7_BLK)
CFLAGS += -DSM_PSP_MOS_GE=$(PSP_MOS_GE)
CFLAGS += -DSM_PSP_DOOR_GE=$(PSP_DOOR_GE) -DSM_PSP_DOOR_SNAP=$(PSP_DOOR_SNAP)
CFLAGS += -DSM_PSP_LAYER_IMG=$(PSP_LAYER_IMG)
CFLAGS += -DSM_PSP_TILE_GEN=$(PSP_TILE_GEN)
CFLAGS += -DSM_PSP_ASYNC=$(PSP_ASYNC)
CFLAGS += -DSM_PSP_VERIFY_GAP=$(PSP_VERIFY_GAP) -DSM_PSP_VERIFY=$(PSP_VERIFY)
CFLAGS += -DPSP_AUDIO_ENABLED=$(PSP_AUDIO) -DPSP_AUDIO_ME=$(PSP_AUDIO_ME) -DSM_PSP_ME_LOG=$(ME_LOG_ON)

# SPC/DSP code runs on the Media Engine, which has no libc/syscalls: an assert()
# that fires there would hang the ME instead of reporting.
src/spc_player.o src/snes/dsp.o: CFLAGS += -DNDEBUG
# dsp.c has hand-written copy/clear loops for the same reason: keep GCC from turning them back into memcpy/memset.
src/snes/dsp.o: CFLAGS += -fno-tree-loop-distribute-patterns

# PSP-only build. PSPSDK supplies its standard libraries through build.mak.
LIBS :=
# me-mist uses the mapper's tables (meCoreSystemTable, meCoreSelectSystemTable), so it comes first.
ifeq ($(PSP_AUDIO_ME),1)
LIBS += -lme-mist -lme-core-mapper
endif
LIBS += -lpspaudiolib \
        -lpspaudio \
        -lpsppower \
        -lpspgu \
        -lm

BUILD_PRX := 1

EXTRA_TARGETS := EBOOT.PBP
PSP_EBOOT_TITLE := スーパーメトロイド

# XMB artwork and sound packed into EBOOT.PBP (pspsdk build.mak hands these to pack-pbp).
# Each file is only used if it exists, so a missing asset never breaks the build.
PSP_ASSET_DIR := assets/psp
PSP_ASSET_FILES :=
ifneq ($(wildcard $(PSP_ASSET_DIR)/ICON0.PNG),)
PSP_EBOOT_ICON := $(PSP_ASSET_DIR)/ICON0.PNG
PSP_ASSET_FILES += $(PSP_EBOOT_ICON)
endif
ifneq ($(wildcard $(PSP_ASSET_DIR)/PIC1.PNG),)
PSP_EBOOT_PIC1 := $(PSP_ASSET_DIR)/PIC1.PNG
PSP_ASSET_FILES += $(PSP_EBOOT_PIC1)
endif
ifneq ($(wildcard $(PSP_ASSET_DIR)/SND0.AT3),)
PSP_EBOOT_SND0 := $(PSP_ASSET_DIR)/SND0.AT3
PSP_ASSET_FILES += $(PSP_EBOOT_SND0)
endif

# Objects don't track CFLAGS, so a stamp file forces a rebuild when these change.
BUILD_STAMP := build/flags_log$(PSP_LOG)_flush$(PSP_LOG_FLUSH_FRAMES)_strips$(PSP_GE_STRIPS)_sw$(PSP_SW_PATH)_win$(PSP_GE_WIN)_smooth$(PSP_GE_SMOOTH_TINT)_glow$(PSP_GE_GLOW)t$(PSP_GE_GLOW_THRESH)g$(PSP_GE_GLOW_GAIN)s$(PSP_GE_GLOW_SRC)_hz$(PSP_GE_HAZE_LIGHT)g$(PSP_GE_HAZE_LIGHT_GAIN)w$(PSP_GE_HAZE_GLOW)c$(PSP_GE_GLOW_CORE)a$(PSP_GE_GLOW_SAT)p$(PSP_GE_HAZE_PULSE)d$(PSP_GE_DITHER)gd$(PSP_GE_GLOW_DITHER)f$(PSP_GE_FOG)fa$(PSP_GE_FOG_ALPHA)_vp$(PSP_VTX_POOL)_tb$(PSP_TRIPLE)_pr$(PSP_PROBES)_vd$(PSP_VRAM_DIRTY)_cr$(PSP_CAP_REUSE)_v16$(PSP_VTX16)_st$(PSP_STATS)_cw$(PSP_CAP_WIN)_bn$(PSP_BENCH)_li$(PSP_LAYER_IMG)_tg$(PSP_TILE_GEN)_as$(PSP_ASYNC)_vg$(PSP_VERIFY_GAP)_m7r$(PSP_M7_REUSE)_swz$(PSP_SWIZZLE)_pr$(PSP_M7_PROBE)_r4$(PSP_M7_ROW4)_blk$(PSP_M7_BLK)_door$(PSP_DOOR_GE)_snap$(PSP_DOOR_SNAP)_aud$(PSP_AUDIO)_me$(PSP_AUDIO_ME)_melog$(ME_LOG_ON).stamp
$(BUILD_STAMP):
	@mkdir -p build
	@rm -f build/flags_*.stamp
	@touch $@
$(OBJS): $(BUILD_STAMP)

# Its own stamp (not flags_*, which the main stamp rule deletes): toggling PSP_BENCH_M7 rebuilds the renderer.
BENCH_M7_STAMP := build/bench_m7_$(PSP_BENCH_M7).stamp
$(BENCH_M7_STAMP):
	@mkdir -p build
	@rm -f build/bench_m7_*.stamp
	@touch $@
src/psp/psp_renderer.o: $(BENCH_M7_STAMP)

# Its own stamp (like BENCH_M7_STAMP): toggling PSP_BENCH_COMPOSE rebuilds the renderer.
BENCH_CMP_STAMP := build/bench_cmp_$(PSP_BENCH_COMPOSE).stamp
$(BENCH_CMP_STAMP):
	@mkdir -p build
	@rm -f build/bench_cmp_*.stamp
	@touch $@
src/psp/psp_renderer.o: $(BENCH_CMP_STAMP)

# Compile-time PNG texture pipeline. Generated headers are searched before src/.
PYTHON ?= python3
PSP_TEXTURE_DIR := assets/psp/textures
PSP_TEXTURE_PNGS := $(wildcard $(PSP_TEXTURE_DIR)/buttons/*.png) \
                    $(wildcard $(PSP_TEXTURE_DIR)/hud/*.png) \
                    $(wildcard $(PSP_TEXTURE_DIR)/message/*.png)
PSP_TEXTURE_STAMP := build/psp_textures.stamp
$(PSP_TEXTURE_STAMP): tools/gen_psp_textures.py $(PSP_TEXTURE_PNGS)
	@mkdir -p build
	@$(PYTHON) tools/gen_psp_textures.py --source $(PSP_TEXTURE_DIR) --output build/generated
	@touch $@

src/psp/psp_renderer.o src/psp/psp_message_assets.o: $(PSP_TEXTURE_STAMP)

include $(PSPSDK)/lib/build.mak

# Its own stamp (like BENCH_M7_STAMP): toggling PSP_MOS_GE rebuilds the renderer.
MOS_GE_STAMP := build/mos_ge_$(PSP_MOS_GE).stamp
$(MOS_GE_STAMP):
	@mkdir -p build
	@rm -f build/mos_ge_*.stamp
	@touch $@
src/psp/psp_renderer.o: $(MOS_GE_STAMP)

# build.mak does not track these headers or generated texture payloads.
src/psp/psp_renderer.o: src/psp/psp_message_font.h src/psp/psp_message_text.h $(PSP_TEXTURE_STAMP)

# Rebuild the EBOOT when an asset changes.
EBOOT.PBP: $(PSP_ASSET_FILES)

.PHONY: all package

all: $(TARGET).prx EBOOT.PBP

package: EBOOT.PBP
	@mkdir -p PSP/GAME/SMPSP
	cp EBOOT.PBP PSP/GAME/SMPSP/
	
# Clean the build
clean: clean_obj clean_data
clean_obj:
	@$(RM) $(wildcard src/*.o src/snes/*.o src/psp/*.o) $(TARGET).elf $(TARGET).prx EBOOT.PBP PARAM.SFO
clean_data:
	@rm -rf PSP/ build/


