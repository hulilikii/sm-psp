#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/stat.h>

#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <psppower.h>
#include <pspaudiolib.h>
#include <pspthreadman.h>
#include <pspdebug.h>

#include "snes/ppu.h"
#include "types.h"
#include "sm_rtl.h"
#include "sm_cpu_infra.h"
#include "config.h"
#include "util.h"
#include "spc_player.h"
#include "psp/psp_renderer.h"
#include "psp/psp_input.h"
#include "psp/psp_log.h"
#if PSP_AUDIO_ENABLED
#include "psp/psp_audio_msu.h"
#endif
#if PSP_AUDIO_ME
#include "psp/psp_audio_me.h"
#endif

PSP_MODULE_INFO("スーパーメトロイド", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(512);
PSP_HEAP_SIZE_KB(-1024);

bool g_debug_flag;
bool g_is_turbo;
bool g_want_dump_memmap_flags;
bool g_new_ppu = true;
bool g_other_image;
struct SpcPlayer *g_spc_player;
Snes *g_snes;
int g_got_mismatch_count;

static uint8_t g_my_pixels[256 * 4 * 240] __attribute__((aligned(16)));
static struct RendererFuncs g_renderer_funcs;
static volatile bool g_running = true;
static bool g_home_dialog_paused;
static bool g_home_resume_wait_release;
static bool g_turbo;
static uint8 g_replay_turbo = true;
static int g_ppu_render_flags;
static int g_snes_width = 256;
static int g_snes_height = 240;
static uint32_t g_frame_ctr;
static char g_app_dir[256];
#if PSP_AUDIO_ENABLED
static bool g_psp_audio_started;
#endif

/* ME quiescence could not be proven (an ME task may still run, or the producer did not stop). Exiting would
 * unmap code and buffers the ME may still use, so the module stays resident: nothing is freed, the log is
 * flushed, and the console must be power-cycled. SM_PSP_ME_PARK_ON_UNSAFE=0 exits anyway. */
#ifndef SM_PSP_ME_PARK_ON_UNSAFE
#define SM_PSP_ME_PARK_ON_UNSAFE 1
#endif
#if PSP_AUDIO_ME
static void NORETURN ParkUnsafe(const char *where) {
  PspLog("ME audio %s: shutdown UNSAFE, module stays resident; power off the console", where);
  PspLog_Flush();
  for (;;) sceKernelDelayThread(1000000);
}
#endif

/* HOME is owned by the firmware in user mode: without an exit callback the
 * button shows the exit dialog and then hangs the app */
static int ExitCallback(int arg1, int arg2, void *common) {
  (void)arg1; (void)arg2; (void)common;
  g_running = false;
  return 0;
}

/* Set by the power callback (callback thread), handled by the main loop. */
static volatile bool g_power_suspended, g_power_resumed;
static volatile int g_sram_suspend_flush = -1;  /* callback thread -> Power_Resume: 1 persisted, 0 pending */
static int PowerCallback(int unused, int flags, void *common);

static int CallbackThread(SceSize args, void *argp) {
  (void)args; (void)argp;
  int cb = sceKernelCreateCallback("exit_cb", ExitCallback, NULL);
  sceKernelRegisterExitCallback(cb);
  int pcb = sceKernelCreateCallback("power_cb", PowerCallback, NULL);
  scePowerRegisterCallback(0, pcb);
  sceKernelSleepThreadCB();
  return 0;
}

static void SetupExitCallback(void) {
  int thid = sceKernelCreateThread("exit_thread", CallbackThread, 0x11, 0x2000, 0, NULL);
  if (thid >= 0)
    sceKernelStartThread(thid, 0, NULL);
}

void NORETURN Die(const char *error) {
  fprintf(stderr, "Error: %s\n", error);
  const bool sram_ok = RtlSramFlush(2000000);  /* newest SRAM snapshot first, bounded */
  PspLog("DIE: %s", error);
  if (!sram_ok)
    PspLog("DIE: the newest SRAM snapshot is NOT on the Memory Stick");
  PspLog_Flush();
#if PSP_AUDIO_ENABLED
  if (g_psp_audio_started) {
    pspAudioSetChannelCallback(0, NULL, NULL);
    pspAudioEnd();
    g_psp_audio_started = false;
  }
#endif
#if PSP_AUDIO_ME
  PspAudioMeShutdown me_sd = PspAudioMe_Shutdown();
  if (me_sd == PSPME_SHUTDOWN_UNSAFE && SM_PSP_ME_PARK_ON_UNSAFE)
    ParkUnsafe("Die");
  if (me_sd != PSPME_SHUTDOWN_UNSAFE)
    PspMsu_Shutdown();
#elif PSP_AUDIO_ENABLED
  PspMsu_Shutdown();
#endif
  sceKernelExitGame();
  for (;;) sceKernelDelayThread(1000000);
}

extern const char *g_rom_error;

static void NORETURN ShowRomLoadError(void) {
  PspLog("ROM load failed: %s", g_rom_error ? g_rom_error : "unknown");
  PspLog_Flush();
  g_renderer_funcs.Destroy();
  pspDebugScreenInit();
  pspDebugScreenSetBackColor(0xFF202020);
  pspDebugScreenSetTextColor(0xFFFFFFFF);
  pspDebugScreenClear();
  pspDebugScreenPrintf(
      "FAILED TO LOAD ASSETS!\n\n"
      "Returning to the home menu.");
  sceKernelDelayThread(4 * 1000 * 1000);
  sceKernelExitGame();
  for (;;) sceKernelDelayThread(1000000);
}

void Warning(const char *error) {
  fprintf(stderr, "Warning: %s\n", error);
  PspLog("WARNING: %s", error);
}

#if PSP_AUDIO_ENABLED

// g_audio_sema guards the SPC/DSP state (held across a whole ME job);
// g_apu_queue_sema guards only the port-write queue (short holds).
static SceUID g_audio_sema = -1;
static SceUID g_apu_queue_sema = -1;

void RtlApuLockRaw(void) {
  if (g_audio_sema >= 0)
    sceKernelWaitSema(g_audio_sema, 1, NULL);
}

void RtlApuUnlockRaw(void) {
  if (g_audio_sema >= 0)
    sceKernelSignalSema(g_audio_sema, 1);
}

bool RtlApuLockTimed(uint32_t timeout_us) {
  if (g_audio_sema < 0)
    return true;
  SceUInt timeout = timeout_us;
  return sceKernelWaitSema(g_audio_sema, 1, &timeout) >= 0;
}

/* false: ME audio owns (or may own) the SPC/DSP state, the caller must skip its state access. The lock is held either way. */
bool RtlApuLock(void) {
  RtlApuLockRaw();
#if PSP_AUDIO_ME
  return PspAudioMe_LockState();
#else
  return true;
#endif
}

void RtlApuUnlock(void) {
#if PSP_AUDIO_ME
  PspAudioMe_UnlockState();
#endif
  RtlApuUnlockRaw();
}

void RtlApuQueueLock(void) {
  if (g_apu_queue_sema >= 0)
    sceKernelWaitSema(g_apu_queue_sema, 1, NULL);
}

void RtlApuQueueUnlock(void) {
  if (g_apu_queue_sema >= 0)
    sceKernelSignalSema(g_apu_queue_sema, 1);
}

// One SPC frame is 534 samples @ ~32040 Hz = 735 frames @ 44100 Hz. The PSP audio
// callback asks for a different block size (1024), so render whole 735-frame
// blocks and hand them out in pieces.
#define SM_AUDIO_BLOCK_FRAMES 735
static int16_t g_audio_block[SM_AUDIO_BLOCK_FRAMES * 2] __attribute__((aligned(64)));
static unsigned g_audio_block_pos = SM_AUDIO_BLOCK_FRAMES;
/* The callback owns audio state while active. HOME pause silences it without
 * consuming PCM or changing the partial-block position. */
static volatile int g_audio_home_paused;
static volatile int g_audio_callback_active;

static void AudioCallback(void *buf, unsigned int reqn, void *pdata) {
  (void)pdata;
  int16_t *out = (int16_t *)buf;
  __sync_add_and_fetch(&g_audio_callback_active, 1);
  if (__sync_fetch_and_add(&g_audio_home_paused, 0)) {
    memset(out, 0, (size_t)reqn * 2 * sizeof(int16_t));
    __sync_sub_and_fetch(&g_audio_callback_active, 1);
    return;
  }
  while (reqn != 0) {
    if (g_audio_block_pos >= SM_AUDIO_BLOCK_FRAMES) {
      RtlRenderAudio(g_audio_block, SM_AUDIO_BLOCK_FRAMES, 2);
      g_audio_block_pos = 0;
    }
    unsigned n = SM_AUDIO_BLOCK_FRAMES - g_audio_block_pos;
    if (n > reqn)
      n = reqn;
    memcpy(out, &g_audio_block[g_audio_block_pos * 2], n * 2 * sizeof(int16_t));
    out += n * 2;
    g_audio_block_pos += n;
    reqn -= n;
  }
  __sync_sub_and_fetch(&g_audio_callback_active, 1);
}

static void Audio_Init(void) {
  g_audio_sema = sceKernelCreateSema("sm-psp-audio", 0, 1, 1, NULL);
  g_apu_queue_sema = sceKernelCreateSema("sm-psp-apuq", 0, 1, 1, NULL);
  if (g_audio_sema < 0 || g_apu_queue_sema < 0)
    Die("sceKernelCreateSema failed");
    
#if PSP_AUDIO_ENABLED
  /* Not inside PspLog(): with PSP_LOG=0 that macro discards its arguments, so
   * the init would never run. */
  const bool msu_ok = PspMsu_Init(g_app_dir);
  PspLog("audio: MSU PCM %s", msu_ok ? "enabled" : "not enabled; using SPC");
  (void)msu_ok;
#endif

#if PSP_AUDIO_ME
  // Before pspAudioInit so no audio callback can race the ME start-up.
  PspAudioMeInit me_init = PspAudioMe_Init(g_spc_player);
  if (me_init == PSPME_INIT_OK)
    PspLog("audio: SPC/DSP running on the Media Engine (MIST task per block)");
  else
    PspLog("audio: Media Engine unavailable (init=%d), using CPU audio", (int)me_init);
#endif

  if (pspAudioInit() < 0)
    Die("pspAudioInit failed");

  g_psp_audio_started = true;
  pspAudioSetChannelCallback(0, AudioCallback, NULL);
  pspAudioSetVolume(0, PSP_VOLUME_MAX, PSP_VOLUME_MAX);
}

static void Audio_Shutdown(void) {
  // Order: stop the audio callback first, then the ME producer and task, then the semaphores.
  pspAudioSetChannelCallback(0, NULL, NULL);
  pspAudioEnd();
  g_psp_audio_started = false;
#if PSP_AUDIO_ME
  PspAudioMeShutdown me_sd = PspAudioMe_Shutdown();
  PspLog("audio: ME shutdown %s", me_sd == PSPME_SHUTDOWN_UNSAFE
             ? "UNSAFE (an ME task may still reference this module)"
             : "quiescent (last task confirmed by marker; ME not stopped, injected syscall entry not restored)");
  if (me_sd == PSPME_SHUTDOWN_UNSAFE) {
    if (SM_PSP_ME_PARK_ON_UNSAFE)
      ParkUnsafe("exit");
    return;  /* the producer may still use the semaphores: leave everything allocated */
  }
#endif

#if PSP_AUDIO_ENABLED
  if (!PspMsu_Shutdown())
    PspLog("audio: MSU reader did not stop; leaving resources allocated");
#endif

  if (g_audio_sema >= 0) {
    sceKernelDeleteSema(g_audio_sema);
    g_audio_sema = -1;
  }
  if (g_apu_queue_sema >= 0) {
    sceKernelDeleteSema(g_apu_queue_sema);
    g_apu_queue_sema = -1;
  }
}

#ifndef SM_PSP_ME_RESTART
#define SM_PSP_ME_RESTART 1  /* 0: after a resume keep using CPU audio */
#endif

/* Callback thread, before the PSP sleeps: park the ME while no job is running. The audio thread carries on
 * with the CPU path (PspAudioMe_IsActive() is false). No PspLog here: it is not thread safe. */
 
#if PSP_AUDIO_ME
static volatile int g_me_suspend_result = -1;
static volatile uint32_t g_me_suspend_us;  /* callback thread writes, Power_Resume logs */
#endif

static void Audio_PowerSuspend(void) {
#if PSP_AUDIO_ME
  /* Parks the producer and gives the stream back to the CPU only if no ME task is unresolved (bounded wait).
   * If it is unresolved the ME stays "owner" (silent) and is not restarted on resume. */
  const uint32_t t0 = sceKernelGetSystemTimeLow();
  PspAudioMeSuspend r = PspAudioMe_Suspend();
  if (r != PSPME_SUSPEND_ALREADY) {  /* the firmware may notify twice; a repeat must not overwrite the real result */
    g_me_suspend_result = (int)r;
    g_me_suspend_us = sceKernelGetSystemTimeLow() - t0;
  }
#endif
}

/* Main thread, after resume: the sleep reset the ME, so start it again. PspAudioMe_Resume first re-runs the
 * suspend if the stream is still ME-owned and restarts only when the state is back with the CPU (it takes the
 * locks itself). On failure CPU audio stays, or silence if the ME still owns the state. */
static void Audio_PowerResume(void) {
#if PSP_AUDIO_ENABLED
  PspMsu_Resume();
#endif
#if PSP_AUDIO_ME && SM_PSP_ME_RESTART
  const uint32_t t0 = sceKernelGetSystemTimeLow();
  PspAudioMeInit r = PspAudioMe_Resume(g_spc_player);
  PspLog("resume: ME audio init=%d (suspend=%d, suspend_us=%u, resume_us=%u) %s", (int)r, g_me_suspend_result,
         (unsigned)g_me_suspend_us, (unsigned)(sceKernelGetSystemTimeLow() - t0),
         r == PSPME_INIT_OK ? "restarted" : r == PSPME_INIT_UNRESOLVED ? "state still ME-owned, silent" : "unavailable, CPU audio");
  g_me_suspend_result = -1;
#endif
}

#else

bool RtlApuLock(void) {
  return true;
}

bool RtlApuLockTimed(uint32_t timeout_us) {
  (void)timeout_us;
  return true;
}

void RtlApuUnlock(void) {
}

void RtlApuLockRaw(void) {
}

void RtlApuUnlockRaw(void) {
}

void RtlApuQueueLock(void) {
}

void RtlApuQueueUnlock(void) {
}

static void Audio_PowerSuspend(void) {
}

static void Audio_PowerResume(void) {
}

#endif

/* HOME pause is separate from power suspend: it preserves the ME producer, its
 * queued PCM, the CPU callback's partial block, and the MSU consumer position. */
static void Audio_HomePauseBegin(void) {
#if PSP_AUDIO_ENABLED
  __sync_lock_test_and_set(&g_audio_home_paused, 1);
#endif
#if PSP_AUDIO_ME
  PspAudioMe_HomePauseRequest();
#endif
}

static bool Audio_HomePauseReady(void) {
#if PSP_AUDIO_ENABLED
  if (__sync_fetch_and_add(&g_audio_callback_active, 0) != 0)
    return false;
#endif
#if PSP_AUDIO_ME
  if (!PspAudioMe_HomePauseReady())
    return false;
#endif
  return true;
}

static void Audio_HomeResume(void) {
#if PSP_AUDIO_ME
  PspAudioMe_HomeResume();
#endif
#if PSP_AUDIO_ENABLED
  __sync_lock_test_and_set(&g_audio_home_paused, 0);
#endif
}

/* Callback thread. Suspend: park ME audio. Resume: only raise a flag, the main loop does the work. */
static int PowerCallback(int unused, int flags, void *common) {
  (void)unused; (void)common;
  bool waking = (flags & (PSP_POWER_CB_RESUMING | PSP_POWER_CB_RESUME_COMPLETE)) != 0;
  if (!waking && (flags & (PSP_POWER_CB_POWER_SWITCH | PSP_POWER_CB_SUSPENDING))) {
    /* Bounded, and only a courtesy: a commit in flight holds scePowerLock so the suspend waits for it, and a
     * snapshot still pending stays in RAM across the suspend and is retried on resume. Logged in Power_Resume. */
    g_sram_suspend_flush = RtlSramFlush(600000) ? 1 : 0;
    Audio_PowerSuspend();
    g_power_suspended = true;
  }
  if (flags & PSP_POWER_CB_RESUME_COMPLETE)
    g_power_resumed = true;
  return 0;
}

static void Power_Resume(void) {
  scePowerSetClockFrequency(333, 333, 166);  /* the firmware may bring the PSP back at a lower clock */
  PspLog("resume: suspended=%d clock cpu=%d bus=%d", (int)g_power_suspended, scePowerGetCpuClockFrequency(),
         scePowerGetBusClockFrequency());
  g_power_suspended = false;
  PspLog("resume: SRAM %s", g_sram_suspend_flush == 1 ? "persisted before suspend" : g_sram_suspend_flush == 0 ? "snapshot still pending, retrying" : "no flush result");
  g_sram_suspend_flush = -1;
  RtlSramKick();
  PspRenderer_Resume();
  Audio_PowerResume();
  /* Power resume can restart the ME producer while the HOME dialog is still open. */
  if (g_home_dialog_paused)
    Audio_HomePauseBegin();
  PspLog_Flush();
}

void RtlDrawPpuFrame(uint8 *pixel_buffer, size_t pitch, uint32 render_flags) {
  (void)render_flags;
  /* The software PPU draws straight into the renderer's frame buffer (no 245 KB copy per frame). */
  const uint8 *src = g_other_image ? g_my_pixels : PspRenderer_FrameBuffer();
  if (src == pixel_buffer)
    return;
  for (int y = 0; y < 240; ++y)
    memcpy(pixel_buffer + y * pitch, src + y * 256 * 4, 256 * 4);
}

#if SM_PSP_LOG
/* Game-logic hitch probe: RtlRunFrame is normally 4-9 ms when the software PPU is skipped. */
static unsigned Ram16(unsigned a) { return g_ram[a] | (unsigned)g_ram[a + 1] << 8; }

extern uint32_t g_dma_us, g_dma_bytes, g_dma_n, g_dma_vram, g_dma_wram;  /* snes.c: $420B DMA cost of this frame */
extern uint32_t g_dma_h, g_cpu_rd, g_ppu_wr;  /* snes.c */
extern uint32_t g_vram_fill_bytes;
extern uint32_t g_dec_fast_calls, g_dec_fast_bytes, g_dec_us, g_dec_slow;

static void LogLogicHitch(uint32_t us) {
  static unsigned logged;
  if (!g_ppu_skip_draw ||
      (us < 15000 && g_dec_us < 500 && g_dma_us < 1000 &&
       !g_vram_fill_bytes && !g_dec_fast_calls && !g_dec_slow) ||
      logged >= 2000)
    return;
  logged++;
  PspLog("LOGIC f=%u us=%u dma_us=%u dma_b=%u dma_n=%u dma_v=%u dma_h=%u dma_w=%u cpurd=%u ppuw=%u gs=%04x room=%04x door=%04x area=%02x apu617=%04x mus=%04x/%04x vram_fill_bytes=%u dec_fast_calls=%u dec_fast_bytes=%u dec_us=%u dec_slow=%u",
         (unsigned)g_frame_ctr, (unsigned)us, (unsigned)g_dma_us, (unsigned)g_dma_bytes, (unsigned)g_dma_n,
         (unsigned)g_dma_vram, (unsigned)g_dma_h, (unsigned)g_dma_wram, (unsigned)g_cpu_rd, (unsigned)g_ppu_wr,
         Ram16(0x998), Ram16(0x79B), Ram16(0x78D),
         (unsigned)g_ram[0x79F], Ram16(0x617), Ram16(0x7F3), Ram16(0x7F5),
         (unsigned)g_vram_fill_bytes, (unsigned)g_dec_fast_calls, (unsigned)g_dec_fast_bytes,
         (unsigned)g_dec_us, (unsigned)g_dec_slow);
}
#define LOG_LOGIC_HITCH(t0) LogLogicHitch(sceKernelGetSystemTimeLow() - (t0))
#define LOG_DMA_RESET() (g_dma_us = g_dma_bytes = g_dma_n = g_dma_vram = g_dma_wram = g_dma_h = g_cpu_rd = g_ppu_wr = g_vram_fill_bytes = g_dec_fast_calls = g_dec_fast_bytes = g_dec_us = g_dec_slow = 0)
#else
#define LOG_LOGIC_HITCH(t0) ((void)(t0))
#define LOG_DMA_RESET() ((void)0)
#endif

static void DrawPpuFrame(void) {
  uint8 *pixel_buffer;
  int pitch;
  g_renderer_funcs.BeginDraw(g_snes_width, g_snes_height, &pixel_buffer, &pitch);
  RtlDrawPpuFrame(pixel_buffer, pitch, g_ppu_render_flags);
  g_renderer_funcs.EndDraw();
}

static void SetupFilesystem(const char *argv0) {
  const char *last_slash = argv0 ? strrchr(argv0, '/') : NULL;

  if (last_slash != NULL && last_slash != argv0) {
    size_t app_dir_len = (size_t)(last_slash - argv0);
    if (app_dir_len >= sizeof(g_app_dir))
      Die("Application path is too long");
    memcpy(g_app_dir, argv0, app_dir_len);
    g_app_dir[app_dir_len] = '\0';
  } else {
    /* PSP launchers normally start the application in its EBOOT directory.
     * Keep that working directory; do not assume ms0: or a fixed folder name. */
    strcpy(g_app_dir, ".");
  }

  if (strcmp(g_app_dir, ".") != 0) {
    int chdir_result = sceIoChdir(g_app_dir);
    if (chdir_result < 0) {
      fprintf(stderr, "sceIoChdir(%s) failed: 0x%08X\n",
              g_app_dir, chdir_result);
      Die("Unable to access the application directory");
    }
  }

  scePowerSetClockFrequency(333, 333, 166);
  SceIoStat st;
  if (sceIoGetstat("saves", &st) < 0) {
    int result = sceIoMkdir("saves", 0777);
    if (result < 0 && sceIoGetstat("saves", &st) < 0) {
      fprintf(stderr, "Unable to create saves directory: 0x%08X\n",
              result);
      Die("Unable to create saves directory");
    }
  }
  if (sceIoGetstat("saves", &st) < 0 || !FIO_S_ISDIR(st.st_mode))
    Die("The saves path exists but is not a directory");
}

int main(int argc, char **argv) {
  (void)argc;
  
  SetupExitCallback();
  SetupFilesystem(argv[0]);
  PspLog_Init();
  PspLog("clock cpu=%d bus=%d", scePowerGetCpuClockFrequency(), scePowerGetBusClockFrequency());
  PspInput_Init();

  /* The PSP renderer is fixed at the native 256x240 software-PPU size. */
  g_snes_width = 256;
  g_snes_height = 240;
  g_ppu_render_flags = kPpuRenderFlags_NewRenderer | kPpuRenderFlags_Height240;

  PspLog("boot: before renderer init");
  PspRenderer_Create(&g_renderer_funcs);
  if (!g_renderer_funcs.Initialize())
    return 1;
  PspLog("boot: renderer ready, loading ROM");

  g_snes = SnesInit("sm.smc");
  if (g_snes == NULL)
    ShowRomLoadError();

  PpuBeginDrawing(g_snes->snes_ppu, PspRenderer_FrameBuffer(), 256 * 4, 0);
  PpuBeginDrawing(g_snes->my_ppu, g_my_pixels, 256 * 4, 0);

  PspLog("boot: ROM loaded, entering main loop");
  PspLog_Flush();
  g_spc_player = SpcPlayer_Create();
  SpcPlayer_Initialize(g_spc_player);
  #if PSP_AUDIO_ENABLED
  Audio_Init();
  #endif

  RtlSramInit(g_app_dir);
  RtlReadSram();
  while (g_running) {
    SceCtrlData pad;
    if (g_power_resumed) {
      g_power_resumed = false;
      Power_Resume();
    }
    sceCtrlPeekBufferPositive(&pad, 1);

    /* PSP_CTRL_HOME is the system-intercepted input bit set while the HOME/exit
     * UI is visible. Do not advance game logic, input, diagnostics, or rendering. */
    if (pad.Buttons & PSP_CTRL_HOME) {
      if (!g_home_dialog_paused) {
        g_home_dialog_paused = true;
        Audio_HomePauseBegin();
      }
      sceKernelDelayThread(10000);
      continue;
    }
    if (g_home_dialog_paused) {
      /* Wait for the CPU callback to exit and the ME producer to stop submitting jobs. */
      if (!Audio_HomePauseReady()) {
        sceKernelDelayThread(1000);
        continue;
      }
      Audio_HomeResume();
      g_home_dialog_paused = false;
      g_home_resume_wait_release = true;
    }

    /* Renderer toggle (software <-> GE): NOTE or SCREEN button, or L+R+SELECT.
     * Edge-triggered. NOTE/SCREEN are not forwarded to the game. */
    {
      static unsigned prev_buttons;
      const unsigned chord = PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_SELECT;
      const unsigned single = PSP_CTRL_NOTE | PSP_CTRL_SCREEN;
      unsigned b = pad.Buttons;
      bool now = (b & single) != 0 || (b & chord) == chord;
      bool before = (prev_buttons & single) != 0 || (prev_buttons & chord) == chord;
      if (now && !before)
        PspRenderer_ToggleGe();
      prev_buttons = b;
    }

    uint16 inputs = PspInput_Read();
    if (g_home_resume_wait_release) {
      /* The dialog-dismiss button may remain held after HOME closes. */
      const unsigned hold = PSP_CTRL_CROSS | PSP_CTRL_CIRCLE | PSP_CTRL_SQUARE | PSP_CTRL_TRIANGLE |
                            PSP_CTRL_START | PSP_CTRL_SELECT | PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER;
      if (pad.Buttons & hold)
        inputs = 0;
      else
        g_home_resume_wait_release = false;
    }
    LOG_DMA_RESET();
    uint32_t t_logic = sceKernelGetSystemTimeLow();
    uint8 is_replay = RtlRunFrame(inputs);
    LOG_LOGIC_HITCH(t_logic);
    ++g_frame_ctr;

#if PSP_AUDIO_ENABLED
    PspMsu_PollDiagnostics();
#endif

    g_snes->disableRender = (g_turbo ^ (is_replay & g_replay_turbo)) &&
                             (g_frame_ctr & (g_turbo ? 0xf : 0x7f)) != 0;
    if (!g_snes->disableRender)
      DrawPpuFrame();
  }

  if (!RtlSramShutdown())  /* before Audio_Shutdown: ParkUnsafe may never return */
    PspLog("sram: exiting with an unpersisted snapshot");
  #if PSP_AUDIO_ENABLED
  Audio_Shutdown();
  #endif
  PspLog("clean exit after %u frames", (unsigned)g_frame_ctr);
  PspLog_Flush();
  g_renderer_funcs.Destroy();
  sceKernelExitGame();
  return 0;
}
