// Glow classes: what glows, and how hard. One line per class; edit a number, rebuild.
//
//   GLOW_CLASS(NAME, kind, thresh, gain)
//
//   kind    GLOW_K_ALL     every pixel of the thing that is brighter than `thresh`.
//           GLOW_K_LIGHTS  only its coloured (saturated) pixels glow, taken at full strength (a lamp, a coloured cap); grey metal, black
//                          and white do not. PSP_GE_GLOW_SAT (0..255) sets how coloured a pixel must be.
//           GLOW_K_HOT     GLOW_K_LIGHTS, and each channel of the light is lifted to at least PSP_GE_GLOW_HOT (176): the light blooms
//                          toward white (a red lamp rose, a green one pale green), so it also shows on things that already have its
//                          colour (Samus's orange suit takes no more red).
//   thresh  0..254: the per-channel level below which a pixel of this class does not glow (higher: fewer pixels glow).
//   gain    1..400: percent of the light above `thresh` that is spread (higher: brighter and wider).
//
// The renderer applies each class's thresh and gain to its own pixels as they are drawn, so every class is independent. The strongest
// gain below is what the hardware's final stage applies; the others are scaled down to theirs before it.
//
// The defaults follow PSP_GE_GLOW_THRESH / PSP_GE_GLOW_GAIN (144 / 300): a class that is not set differently is exactly the glow it
// was before the classes. A class that is not in view costs nothing.
//
// Where each class is used (the first six are built in; the others are named by the entries of psp_glow_list.h as PSP_GLOW_<NAME>):
//   SPRITES     sprites of the whitelist's GLOW_SPRITE / GLOW_ENEMY_SPRITE entries that name it (none does by default)
//   SPR_VISOR   Samus's visor (GLOW_SPRITE)
//   SPR_BEAM    Samus's beam shots (GLOW_SPRITE)
//   LAVA        the layer-3 pixels of lava and acid rooms
//   RAIN        the lightning of a rain room: BG palette 5 colours 4..11 while it strikes   (always GLOW_K_ALL)
//   CINE        the whole picture of the fly-to-Ceres cutscene             (always GLOW_K_ALL)
//   CINE_BOOM   the whole picture of the Ceres explosion, the gunship leaving it and flying to Zebes   (always GLOW_K_ALL)
//   DOOR_BLUE   blue door caps (closed, and opening)
//   DOOR_LIGHT  red, green and yellow door caps
//   STATION     map, energy and missile stations
//   GATE        the lamps of the gate switches
//   SHUTTER     the shutters
GLOW_CLASS(SPRITES,    GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(LAVA,       GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(RAIN,       GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(CINE,       GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(DOOR_BLUE,  GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(DOOR_LIGHT, GLOW_K_HOT,    120, 400)  // red / green / yellow caps: a lower threshold, the most gain, and a light that blooms toward white
GLOW_CLASS(STATION,    GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(GATE,       GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(SHUTTER,    GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(SPR_VISOR,  GLOW_K_ALL,    0, 400)    // a few pixels of one colour: all of it, the most gain
GLOW_CLASS(SPR_BEAM,   GLOW_K_ALL,    0, 300)
GLOW_CLASS(CINE_BOOM,  GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
