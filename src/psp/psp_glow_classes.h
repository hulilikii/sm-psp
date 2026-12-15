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
//           GLOW_K_BOOST   a dim, pulsing colour made visible: each channel is multiplied so that `thresh` (here the brightest level the
//                          colour reaches) becomes 255, the hue and the pulse kept (the gunship's red bands dim in and out).
//           GLOW_K_TINT    any colour above a dim floor glows PSP_GE_GLOW_TINT (a fixed colour: purple), as bright as the pixel is.
//           GLOW_K_FLAME   a flame (sprites only): every colour that is not near black glows at full strength whatever its own level, lifted toward white
//                          as for GLOW_K_HOT, so a dim colour of the flame (and a white or an already saturated one) glows as well.
//           GLOW_K_RED     any colour glows pure red, as bright as its strongest channel (the red cap's lavender and magenta shades).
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
//   SPR_BEAM    Samus's beam shots and charge (GLOW_SPRITE on the beam palette)
//   SPR_ABILITY Samus herself while a special palette is on: speed boosting, screw attack, the speed booster shine, shinesparking, crystal flash
//   SPR_EYE     the eyes and small lights of Ridley, the pirates, Fune, Powamp, Spore Spawn, Shaktool and Alcoon: a small indicator-LED glow, the colour of the light
//               itself (not lifted toward white), with a short reach
//   EPROJ_BEAM  the enemies' beams, by the enemy projectile that draws them (GLOW_EPROJ): pirate / Mother Brain lasers, Mother Brain's rings, hand
//               beam and rainbow beam, the work robots' lasers, Golden Torizo's eye beam
//   SPR_BOMB    Samus's bombs (the ball's yellow and purple only, not its white)
//   SPR_FLASH   an enemy or boss flashing white from a hit (the game draws it with OBJ palette 0, the white one)
//   ITEM        item orbs and chozo balls: the flashing white (their PLMs)
//   SHIP_GREEN  the Crateria gunship's cockpit glass (green)
//   SHIP_RED    the gunship's flashing red bands
//   ELEVATOR    the moving elevator itself (enemy)
//   ELEVATOR_TUBES the elevator platform's two electric tubes (ELEVATOR_LAMPS: its blinking yellow lamps); rectangles: kGlowElevator
//   SAVE_FLASH  the save station's red and yellow lights while it saves
//   SAMUS_LOADING Samus's green energy as she returns from a save (starting or loading a game)
//   CERES_PAD   the Ceres Station elevator pad, the orange one Samus rides down at the start (sprites; a small one, so a low threshold)
//   CERES_PAD_REST the Ceres Station platform once the pad has arrived (its Mode 7 tiles, from the picture: GLOW_K_ALL)
//   CERES_BEACON   the Ceres Station elevator beacon, the yellow light below the platform (Mode 7, from the picture: GLOW_K_ALL)
//   LAVA        the layer-3 pixels of lava and acid rooms
//   RAIN        the lightning of a rain room: BG palette 5 colours 4..11 while it strikes   (always GLOW_K_ALL)
//   DOOR_BLUE   blue door caps (closed, and opening)
//   DOOR_LIGHT  green and yellow door caps
//   DOOR_RED    red door caps: BG palette 2 colours 1..3 only, emitted as red light (GLOW_K_RED)
//   STATION     map, energy and missile stations
//   GATE        the lamps of the gate switches
//   WRECKED_SHIP_BG the Wrecked Ship's two animated green background-lamp colours.
//   WRECKED_SPARK the Wrecked Ship spark enemy, its falling projectiles and trail.
//   BRINSTAR_SPORES_BG Green Brinstar and Spore Spawn's animated blue background spores.
//   BEACON_BG   the flashing orange beacon lights of the Statues Hallway (and the same beacon in the rooms that share it): BG palette 7 colours
//               1..3 and Dh while the "beacon flashing" palette FX ($8D:F781) runs. The glow follows the palette's pulse: dim, bright, dim.
//   TOURIAN_BG  Tourian's animated red background lights (BG palette 7 colours 4 and 8..E), while palette FX $8D:F7A1 runs.
//   KRAID_EYE_BG Kraid's eye (BG palette 7 colours 1..3), while the game lights it after a shot: the glow follows the palette's rise to yellow and its fall back.
//   CERES_DOOR_HOT Ceres's melted door heat: BG palette 5 colours 2..4, only while CeresDoor_Func_5 / _7 runs; the live palette pulse drives it.
//   ENEMY_BODY  enemy bodies and large coloured parts (psp_glow_list.h): every pixel of the listed colours glows, as for the beam shots.
//   ENEMY_FIRE  fire of Norfair's enemies (their orange / red parts, trails, fireballs): glows like the lava (LAVA): hue kept, dark shades dropped.
//   ENEMY_FIRE_SOFT  the same for a large fire-coloured body (Kago): a lower gain, so it does not outshine its surroundings.
//   ENEMY_FLAME Geruta's dedicated flame helper and the Ripper / Ripper II jet flames: selected sprite colours, GLOW_K_FLAME.
//   BLAST       the white / yellow circles of the power bomb (pre-explosion, explosion, afterglow) and the crystal flash (PSP_GE_GLOW_SRC bit 8): the
//               pixels of the scene inside the HDMA window that carries the fixed colour, grown a few pixels past its edge (soft edge). Its own class, so
//               the circles are tuned apart from the explosion sprites (SPR_BOOM). Appended after ELEVATOR_LAMPS: a box class, never drawn from a CLUT.
//   BLAST_PRE   the dim pre-explosion flash of the power bomb and the Ceres explosion (BLAST from the explosion on)
//   BLAST_MB    the same for Mother Brain's rainbow beam
//   BLAST_CRYSTAL the crystal flash's inside (BLAST keeps its soft edge): Samus and her pink stay visible
//   ENDING_BOOM the whole picture of the ending's Zebes destruction scenes ($8B:D6F2..DA1A): bright parts only
//   TORIZO_FX   Bomb / Golden Torizo's eyes and belly (OBJ palette 1 colours 9..E while the fight's belly palette FX runs): the pulse is kept.
GLOW_CLASS(SPRITES,    GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(LAVA,       GLOW_K_ALL,    80, 170)  // the lava's own hue: a gain that keeps orange orange (400 clipped every channel: yellow); only its top rows emit (kGlowLavaBand)
GLOW_CLASS(RAIN,       GLOW_K_ALL,    160, 400)  // lightning: only its near-white pixels, at the most gain, so the flash blooms white
GLOW_CLASS(DOOR_BLUE,  GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(DOOR_LIGHT, GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)  // green / yellow caps
GLOW_CLASS(DOOR_RED,   GLOW_K_RED,    0, 150)  // red caps: gain sets how much red light they cast
GLOW_CLASS(STATION,    GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(MAP_STATION,GLOW_K_LIGHTS, 120, 150) // Map station: subdued glow
GLOW_CLASS(GATE,       GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(SPR_FLASH,  GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(ITEM,       GLOW_K_ALL,    SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(SHIP_GREEN, GLOW_K_ALL,    100, 225)  // the cockpit glass: green
GLOW_CLASS(SHIP_RED,   GLOW_K_BOOST,  112, 300)  // the bands: the flashing palette entry ($8D:CA4E, red up to about 115) scaled to full, so it dims in and out with the graphics; the most gain
GLOW_CLASS(SPR_ENERGY, GLOW_K_TINT,   0, 200)    // the energy drops: purple (a quarter less than the beam shots' 300)
GLOW_CLASS(ELEVATOR,   GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, 250)
GLOW_CLASS(ELEVATOR_TUBES, GLOW_K_ALL, 72, 300)  // the arcs; 72 is above every unlit colour of the six elevator tilesets
GLOW_CLASS(EPROJ_BEAM, GLOW_K_ALL,    0, 200)    // the enemies' beams: the same as Samus's beam shots (SPR_BEAM)
GLOW_CLASS(SPR_BOOM,   GLOW_K_ALL,    0, 250)    // explosions and fireballs: the same as the beam shots (SPR_BEAM)
GLOW_CLASS(SPR_BOMB,   GLOW_K_LIGHTS,    0, 400)
GLOW_CLASS(SPR_EYE,    GLOW_K_LIGHTS, 0, 320)    // eyes and small lights, like an indicator LED: the light's own hue at full strength (GLOW_K_HOT lifted it toward white), a low gain so it stays a gentle cast near the eye (psp_glow_list.h picks the colours)
GLOW_CLASS(SAVE_FLASH, GLOW_K_LIGHTS, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
GLOW_CLASS(SAMUS_LOADING, GLOW_K_ALL, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)  // like SPR_ABILITY: Samus herself, from the picture's sprite colours
GLOW_CLASS(CERES_BEACON, GLOW_K_ALL, 64, 350)  // the yellow / orange pulse of the beacon: a low threshold, so the dim steps of the pulse still light
GLOW_CLASS(CERES_PAD, GLOW_K_LIGHTS, 64, 250)  // a 28 x 8 pixel sprite: the ELEVATOR class (threshold 144) leaves almost nothing of its dark orange
GLOW_CLASS(CERES_PAD_REST, GLOW_K_ALL, 64, 250)  // the platform at rest: the same strength as the pad sprite (CERES_PAD) on the way down

GLOW_CLASS(WRECKED_SHIP_BG, GLOW_K_ALL, 0, 250)  // BG palette 4 colours C/D while the Wrecked Ship power FX is active
GLOW_CLASS(WRECKED_SPARK,  GLOW_K_ALL, 0, 300)  // Wrecked Ship sparks, falling projectiles and their trail
GLOW_CLASS(BRINSTAR_SPORES_BG, GLOW_K_ALL, 0, 250)  // BG palette 7 colours 1..3; follows the original palette pulse
GLOW_CLASS(BEACON_BG, GLOW_K_ALL, 64, 350)  // the beacon lights: the Ceres beacon's strength (CERES_BEACON); its dim steps (red 80..128) still light, and fade with the pulse. Must stay below class 32 (a BG light class)
GLOW_CLASS(TOURIAN_BG, GLOW_K_ALL, 0, 250)  // Tourian red background lights: low gain, follows the original palette animation
GLOW_CLASS(KRAID_EYE_BG, GLOW_K_ALL, 0, 300)  // Kraid's eye: BG palette 7 colours 1..3 while he is shot ($A7:B6D7 raises them to yellow, $A7:B73D lets them fall back); follows the palette. Must stay below class 32 (a BG light class), so it sits before KOMA
GLOW_CLASS(CERES_DOOR_HOT, GLOW_K_ALL, 64, 300)  // BG palette 5 colours 2..4; follows the melted door's eight-step palette pulse
GLOW_CLASS(SPR_ABILITY, GLOW_K_ALL, SM_PSP_GE_GLOW_THRESH, SM_PSP_GE_GLOW_GAIN)
//   GADORA_EYE  Gadora's eye (the eye door, PLM setup $84:DA8C): a faint, gentle glow of its brighter pixels. A box class: appended at the end.
GLOW_CLASS(SPR_BEAM,   GLOW_K_ALL,    0, 300)
GLOW_CLASS(KOMA, GLOW_K_BOOST, 248, 275)  // Koma face-block / Morph Ball Eye inner glow: animated OBJ palette colours 9..12, 
GLOW_CLASS(ENEMY_BODY, GLOW_K_ALL, 0, 115)  // enemy bodies / large parts: the same as the beam shots (SPR_BEAM); lower the gain here if they are too strong
GLOW_CLASS(ENEMY_FIRE, GLOW_K_ALL, 64, 300)  // fire of enemies: the hot colours at the most gain, the dark reds and browns below the threshold (the lava has its own, softer class)
GLOW_CLASS(ENEMY_FIRE_SOFT, GLOW_K_ALL, 32, 200)  // Kago: hue kept (no lift toward white: not GLOW_K_HOT), well under the lava's gain
GLOW_CLASS(TORIZO_FX, GLOW_K_ALL, 0, 250)  // no threshold: the belly's pulse (bright, dim, bright) shows as it is drawn
GLOW_CLASS(ENEMY_FLAME, GLOW_K_FLAME, 0, 150)  // Geruta jet and Ripper flames: all selected colours glow, including their dim animation steps
GLOW_CLASS(SQUEEPT_FLAME, GLOW_K_FLAME, 0, 325)  // Squeept rocket flame: stronger halo without changing other small flames
GLOW_CLASS(ELEVATOR_LAMPS, GLOW_K_ALL, 72, 250)  // 1 and 2 pixel lamps: the most gain. Kept last (classes drawn from a CLUT must be < 32)
GLOW_CLASS(BLAST, GLOW_K_ALL, 80, 200)  // blast circles: the yellow (fixed colour 14,14,10 rising to 26,26,0) and white (26,26,26) stages are all above 80; the hue of each pixel is kept
GLOW_CLASS(BLAST_MB, GLOW_K_ALL, 80, 200)  // Mother Brain's rainbow beam: two thirds of BLAST's gain
GLOW_CLASS(BLAST_CRYSTAL, GLOW_K_LIGHTS, 80, 64)  // crystal flash, inside the circle
GLOW_CLASS(SPR_CRYSTAL, GLOW_K_LIGHTS, 80, 64)
GLOW_CLASS(BLAST_CRYSTAL_EDGE, GLOW_K_LIGHTS, 80, 200)
GLOW_CLASS(ENDING_BOOM, GLOW_K_ALL, 96, 200)  // the ending's Zebes explosion scenes: whole picture
GLOW_CLASS(GUNSHIP_ENGINE, GLOW_K_ALL, 0, 400)  // the white engine flicker in the Ceres and Zebes intro Mode 7 scenes
GLOW_CLASS(GADORA_EYE, GLOW_K_ALL, 32, 180)  // Gadora's eye (the eye door's eye PLM): a very light glow, about a third of the doors' strength; only its brighter pixels
GLOW_CLASS(BEETOM_EYE, GLOW_K_BOOST, 112, 300)  // Beetom's red eye: preserve the source palette's brightness pulse
GLOW_CLASS(BLAST_PRE, GLOW_K_ALL, 32, 200)  // the pre-explosion flash: its fixed colour (about 16/31) is mostly below BLAST's threshold. A box class
GLOW_CLASS(STATUE_EYE, GLOW_K_ALL, 24, 200)  // the Tourian entrance statue's coloured eyes and the souls that leave it (sprites, OBJ palette 7: yellow, red, blue, green): the colour of each pixel, so the glow takes the boss's colour and follows the eye's fade
GLOW_CLASS(DRAYGON_SPARK, GLOW_K_ALL, 120, 300)  // the electric charge of Draygon's damaged cannons (PLM frames $A02D.. / $A165..): only the bright pixels of its blocks. A box class: appended at the end
