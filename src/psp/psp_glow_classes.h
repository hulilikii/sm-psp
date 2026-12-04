// Glow classes: what glows, and how hard. One line per class; edit a number, rebuild.
//
//   GLOW_CLASS(NAME, kind, thresh, gain)
//
//   kind    GLOW_K_ALL     every pixel of the thing that is brighter than `thresh`.
//           GLOW_K_LIGHTS  only its coloured (saturated) pixels glow, taken at full strength (a lamp, a coloured cap); grey metal, black
//                          and white do not. PSP_GE_GLOW_SAT (0..255) sets how coloured a pixel must be.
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
//   SPRITES     Samus, shots, enemies
//   LAVA        the layer-3 pixels of lava and acid rooms
//   RAIN        the whole picture of a rain room (the lightning)           (always GLOW_K_ALL)
//   CINE        the whole picture of the fly-to-Ceres cutscene             (always GLOW_K_ALL)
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
GLOW_CLASS(DOOR_LIGHT, GLOW_K_LIGHTS, 120, 400)  // red / green / yellow caps are dimmer than the blue ones: a lower threshold, the most gain
GLOW_CLASS(STATION,    GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(GATE,       GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(SHUTTER,    GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
