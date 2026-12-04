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

// Gates: the switch lamps. The gate triggers are level blocks; the shotblock PLMs ($84:C836 downwards, $84:C73A upwards gate) draw the
// same coloured switches (blue left/right, red, green, yellow) as PLM blocks.
GLOW_GATES(PSP_GLOW_GATE)
GLOW_PLM(fnPlmSetup_C836_DownwardsGateShootblock, PSP_GLOW_GATE)
GLOW_PLM(fnPlmSetup_C73A_UpwardsGateShootblock, PSP_GLOW_GATE)

// Shutters (enemies)
GLOW_ENEMY(fnTimedShutter_Init, PSP_GLOW_SHUTTER)
GLOW_ENEMY(fnShootableShutter_Init, PSP_GLOW_SHUTTER)
GLOW_ENEMY(fnHorizontalShootableShutter_Init, PSP_GLOW_SHUTTER)
