// Glow whitelist: what glows beyond the built-in sources (sprites, door caps, lava / acid, rain). Add a line, rebuild; nothing else.
// It is read by PspGlow_ListBoxes (sm_84.c); an entry only matters while its thing is in the room and in view.
//
//   GLOW_PLM(setup, class)    a PLM (station, machine, any object the room's PLM list draws): the blocks it draws.
//                            setup: its setup routine, fnPlmSetup_* from funcs.h (the 16-bit pointer at the start of the PLM's header).
//   GLOW_ENEMY(init, class)   an enemy species: its hit box. init: its init routine, fn<Name>_Init from funcs.h (EnemyDef.ai_init).
//   GLOW_GATES(class)        the gate triggers: the shootable level blocks (BTS 46h..4Dh) that are the lamps of the blue (beam), red (missile),
//                            green (super missile) and yellow (power bomb) switches of the gates.
//
//   class  one of the classes of psp_glow_classes.h, written PSP_GLOW_<NAME>: it sets how the thing glows (all of it or only its coloured
//          pixels, and its own threshold and gain). Add a class there to tune something on its own.
//
// Inside its box the thing is redrawn from the scene's own tiles / sprites (so what lies in front of it hides it), then goes through the
// ordinary bright pass and blur.

// Map station, energy and missile recharge machines (the *Access PLMs are the invisible doorway blocks beside them)
GLOW_PLM(fnPlmSetup_B6D3_MapStation, PSP_GLOW_STATION)
GLOW_PLM(fnPlmSetup_PlmB6DF_EnergyStation, PSP_GLOW_STATION)
GLOW_PLM(fnPlmSetup_PlmB6EB_EnergyStation, PSP_GLOW_STATION)  // the missile machine (PLM B6EB); the setup is named after its neighbour

// Gates: the switch lamps. The gate trigger blocks (BTS 46h..4Dh, GLOW_GATES) and the gate shotblock PLMs ($C836 downwards, $C83A upwards:
// set up by $84:C6E0 and $84:C73A) are the coloured switches (blue left/right, red, green, yellow) that open and close a gate (PLMs $C826..
// $C832); the gate is not lit, only its lamp.
GLOW_GATES(PSP_GLOW_GATE)
GLOW_PLM(fnPlmSetup_C836_DownwardsGateShootblock, PSP_GLOW_GATE)
GLOW_PLM(fnPlmSetup_C73A_UpwardsGateShootblock, PSP_GLOW_GATE)

// Shutters: enemies ($A2), not blocks or PLMs, so their hit box and sprite, not level data: the growing shutter ($D4FF, grows when its timer
// runs out or Samus comes near), the shootable ($D53F) and destroyable ($D5BF) shutters (both initialised by fnShootableShutter_Init) and
// the horizontal shutter ($D57F). All share one palette and graphics. The up/down mover platform ($D5FF) shares their code and is not listed.
GLOW_ENEMY(fnTimedShutter_Init, PSP_GLOW_SHUTTER)
GLOW_ENEMY(fnShootableShutter_Init, PSP_GLOW_SHUTTER)
GLOW_ENEMY(fnHorizontalShootableShutter_Init, PSP_GLOW_SHUTTER)
