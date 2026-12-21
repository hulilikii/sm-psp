#ifndef GLOW_ENEMY_ID_SPRITE  // the by-ID forms matter only where the enemy sprite rules are built (sm_84.c PspGlow_SpriteRules)
#define GLOW_ENEMY_ID_SPRITE(id, span, cols, cls)
#define GLOW_ENEMY_ID_PAL_FX_SPRITE(id, pal, fx, span, cols, cls)
#define GLOW_LIST_ID_DEFAULTS_
#endif
#ifndef GLOW_ENEMY_SPRITE_TILES
#define GLOW_ENEMY_SPRITE_TILES(fn, pmask, pvalue, lo, hi, cols, cls)
#define GLOW_LIST_ENEMY_SPRITE_TILES_DEFAULTS_
#endif
#ifndef GLOW_ENEMY_OAM
#define GLOW_ENEMY_OAM(id, pmask, pvalue, cols, cls)
#define GLOW_LIST_ENEMY_OAM_DEFAULTS_
#endif
// Glow whitelist: what glows beyond the built-in sources (sprites, door caps, lava / acid, rain). Add a line, rebuild; nothing else.
// It is read by PspGlow_ListBoxes (sm_84.c); an entry only matters while its thing is in the room and in view.
//
//   GLOW_PLM(setup, class)    a PLM (station, machine, any object the room's PLM list draws): the blocks it draws.
//   GLOW_PLM_LIST(list, class) the same for a PLM named by its instruction list (the PLM entry's second word), for PLMs that share a setup.
//   GLOW_SAMUS_SPECIAL(colours, class)
//                            Samus's own sprites (OBJ palette 4), those colours, only while she wears a special palette (speed boosting,
//                            screw attack, shine, shinespark, crystal flash, beam charge, pseudo screw attack, charged shot).
//                            setup: its setup routine, fnPlmSetup_* from funcs.h (the 16-bit pointer at the start of the PLM's header).
//   GLOW_ENEMY(init, class)   an enemy species: its hit box. init: its init routine, fn<Name>_Init from funcs.h (EnemyDef.ai_init).
//   GLOW_SPRITE(pal, tile_lo, tile_hi, colours, class)
//                            sprites by what they are drawn with: an OAM entry whose OBJ palette is `pal` (0..7, 8 = any) and whose first tile
//                            number (0..0x1FF, name table bit included) is tile_lo..tile_hi glows, and only its palette colours whose bit is
//                            set in `colours` (bit n = colour n of the 16; colour 0 is transparent): 1u << 4 is colour 4 only. The first
//                            rule that matches a sprite wins. Nothing else in a sprite glows.
//   GLOW_ENEMY_SPRITE(init, tiles, colours, class)
//                            the same for an enemy species (init as GLOW_ENEMY): each enemy of it in the room is matched by its own OBJ
//                            palette and its first tile and the next tiles - 1 (0x40 covers a large one).
//   GLOW_EPROJ(id, colours, class)
//                            the sprites an enemy projectile draws, by the projectile's identity: id is its definition in bank $86 (the
//                            addr_* of ida_types.h, what eproj_id holds), colours as GLOW_SPRITE. DrawEprojs notes which OAM entries each
//                            projectile wrote; only those entries glow (checked against the OAM the frame is drawn from), whatever their
//                            palette and tiles, so a sprite that merely shares them does not. Takes the sprite before the GLOW_SPRITE rules.
//   GLOW_SPRITE_IF(init, pal, tile_lo, tile_hi, colours, class)
//                            GLOW_SPRITE, only while an enemy of that species (init as GLOW_ENEMY) is in the room.
//   GLOW_PLM_DRAW(init, draw, class)
//                            GLOW_PLM, only while the PLM's current draw instruction is `draw` (its instruction list picks the frame).
//   GLOW_SAMUS_LOADING(colours, class)
//                            Samus's own sprites (OBJ palette 4), those colours only, while a "Samus loading" palette FX object is alive.
//   GLOW_M7_RECT(room, x0, y0, x1, y1, class)
//                            a rectangle of the Mode 7 plane (plane pixels, x1 / y1 exclusive; tile = 8 pixels), while room (the room id, $79B) is
//                            loaded in Mode 7: its screen position follows the Mode 7 matrix. Taken from the finished picture, so the class must
//                            be a GLOW_K_ALL one (the threshold picks the bright pixels).
//   GLOW_M7_COLOURS(room, first, last, class)
//                            the Mode 7 tiles that hold pixels of colour index first..last (CGRAM index 0..255: palette p colour c = p * 16 + c),
//                            found in VRAM while the room is loaded, as one box. Same class rule.
//   GLOW_M7_RECT_COLOURS(room, x0, y0, x1, y1, first, last, class)
//                            only the pixels of the picture that show the plane rectangle (plane pixels, x1 / y1 exclusive) AND whose Mode 7 colour
//                            index (CGRAM 0..255) is first..last glow, as a mask of the picture: nothing else in the rectangle does. Same room rule
//                            and a GLOW_K_ALL class.
// GLOW_ENEMY_ID_SPRITE(id, span, cols, class)
//                            GLOW_ENEMY_SPRITE for one species by its enemy ID ($A0 header address), where several share an init routine.
// GLOW_ENEMY_ID_PAL_FX_SPRITE(id, pal, fx, span, cols, class)
//                            the same for one OBJ palette only, and only while the palette FX object `fx` is alive.
//   GLOW_GATES(class)        the gate triggers: the shootable level blocks (BTS 46h..4Dh) that are the lamps of the blue (beam), red (missile),
//                            green (super missile) and yellow (power bomb) switches of the gates.
//
//   class  one of the classes of psp_glow_classes.h, written PSP_GLOW_<NAME>: it sets how the thing glows (all of it or only its coloured
//          pixels, and its own threshold and gain). Add a class there to tune something on its own.
//
// Inside its box the thing is redrawn from the scene's own tiles / sprites (so what lies in front of it hides it), then goes through the
// ordinary bright pass and blur.

// Sprites. Only what is listed here glows, and only in the colours listed (palettes are the game's, bank $9A/$9B: OBJ palette 4 is Samus's
// suit palette, 5 the common sprites (explosions, pickups), 6 the beam; 1, 2, 3 and 7 are the enemies' of the room; 0 the white flash).
// The beam shots are drawn with the beam palette (OBJ palette 6, loaded per beam: $82:E151): all its colours. (A frozen enemy is drawn with
// it too, $A0 enemy drawing: palette_index 0xC00.)
// A frozen enemy does not glow: PspGlow_SpriteRules puts a rule without colours for each in front of this one (first match wins).
GLOW_SPRITE(6, 0x000, 0x1FF, 0xFFFEu, PSP_GLOW_SPR_BEAM)
// Explosions glow like the beam shots. Samus's (missile, super missile, bomb, power bomb: bank $93 spritemaps) and the
// enemies' (the dust cloud / explosion enemy projectile, $86:E509, spritemaps $8D:B3xx..B4xx) are all drawn with OBJ palette 5 and these
// first tiles: the power bomb 0x26..27, the small core 0x5F, the bomb and normal explosions 0x70..74 0x7A..7B 0x8A..8B, the missile and small
// ones 0x90..96, the super missile and big ones 0xB0..BB 0xC2. (The beam's own explosions are palette 6, the rule above.) The dust
// puffs and the ammo pickups are not listed.
GLOW_SPRITE(5, 0x026, 0x027, 0xFFFEu, PSP_GLOW_SPR_BOOM)
// The bomb itself (spritemaps $93:AD45..AD5A, one tile per frame, OBJ palette 5): only the centre's colours glow, not the white of the ball.
// Palette 5 ($9A:81A0): colour 2 = 033B yellow, colour 5 = 7C1D bright purple (1 = 7F5A is the white). Which of them the ball's centre uses per
// frame is in the sprite graphics, not in the disassembly: if the glow is off, change the colour numbers here (bit n = colour n).
GLOW_SPRITE(5, 0x04C, 0x04F, 0xFFFEu, PSP_GLOW_SPR_BOMB)
// The dud-shot / tiny explosion's first two frames ($86:E17E, spritemaps $8D:B154..B161): single 8x8 sparks, tiles 0x53 and 0x51.
GLOW_SPRITE(5, 0x051, 0x051, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x053, 0x053, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x05F, 0x05F, 0xFFFEu, PSP_GLOW_SPR_BOOM)
// The later frames of the small explosion use tiles 0x60..0x63 (OBJ palette 5): Kago bugs and Kraid rocks when shot, and the dud-shot tiny explosion.
GLOW_SPRITE(5, 0x060, 0x063, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x070, 0x074, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x07A, 0x07B, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x08A, 0x08B, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x090, 0x096, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x0B0, 0x0BB, 0xFFFEu, PSP_GLOW_SPR_BOOM)
GLOW_SPRITE(5, 0x0C2, 0x0C2, 0xFFFEu, PSP_GLOW_SPR_BOOM)
// The energy drops (enemy projectile $F337 pickups, spritemaps $8D:C064..C0C2): small 0x3D 0x3E 0x41 0x42, big 0x44..46. They glow purple.
// (The missile and super missile drops flash to palette 0 and glow white, the flash rule below.)
GLOW_SPRITE(5, 0x03D, 0x03E, 0xFFFEu, PSP_GLOW_SPR_ENERGY)
GLOW_SPRITE(5, 0x041, 0x042, 0xFFFEu, PSP_GLOW_SPR_ENERGY)
GLOW_SPRITE(5, 0x044, 0x046, 0xFFFEu, PSP_GLOW_SPR_ENERGY)
// Ridley's fireball ($86:9642): tag only the OAM written by this projectile.
// This is independent of its room palette and avoids glowing unrelated sprites that reuse its graphics.
GLOW_EPROJ(0x9642, 0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)
// The abilities: Samus's special palettes (bank $91 $D9B2..$DB93, tables in $9B) replace her suit palette: all her colours glow while one is on.
GLOW_SAMUS_SPECIAL(0xFFFEu, PSP_GLOW_SPR_ABILITY)
// A damaged enemy or boss is drawn with palette_index 0 on alternate frames while its flash timer runs ($A0 enemy drawing, flash_timer): OBJ
// palette 0, the white palette ($82:E160).
GLOW_SPRITE(0, 0x000, 0x1FF, 0xFFFEu, PSP_GLOW_SPR_FLASH)
// The Crateria gunship (enemies $D07F top, $D0BF bottom; palette $A2:A59E, OBJ palette 7): the cockpit glass is colours 9 and 10 (green: 3BE0,
// 2680); the red bands are colour 15, which the palette FX "gunship glow" ($8D:CA4E, colour index 1FEh) flashes from black to dark red.
// A sprite takes the first rule that matches its palette and tiles, so the green and the red rule of one enemy (the same tiles) are one rule
// for it: PspRenderer's GlowBuildRules gives each colour to the first of such rules that lists it. Keep the two lines of an enemy together.
GLOW_ENEMY_SPRITE(fnGunshipTop_Init, 0x80, (1u << 9) | (1u << 10), PSP_GLOW_SHIP_GREEN)
GLOW_ENEMY_SPRITE(fnGunshipBottom_Init, 0x80, (1u << 9) | (1u << 10), PSP_GLOW_SHIP_GREEN)
GLOW_ENEMY_SPRITE(fnGunshipTop_Init, 0x80, 1u << 15, PSP_GLOW_SHIP_RED)
GLOW_ENEMY_SPRITE(fnGunshipBottom_Init, 0x80, 1u << 15, PSP_GLOW_SHIP_RED)
// Ridley (Ceres and Norfair: one init routine, $A6:A0F5; OBJ palette 7, $A6:E14F): the eye is the bright orange, colour 12 (031F; colour 13, 01DA, is
// the darker orange).
// His own tiles are the 0x100 after his first one.
GLOW_ENEMY_SPRITE(fnCeresRidley_Init, 0x100, (1u << 12) | (1u << 13) | (1u << 14), PSP_GLOW_SPR_EYE)
// Space Pirates: six palette variants; eye colours D/E/F. Span 0: the game gives a pirate 0x60 tiles ($A0 header $0C00 / 32) and the next enemy's tiles start
// right after them (a Cacatac, a stone zoomer); the earlier span of 0xC0 made their sprites glow with the pirate's eyes.
GLOW_ENEMY_SPRITE(fnWalkingSpacePirates_Init, 0,     (1u << 13) | (1u << 14) | (1u << 15), PSP_GLOW_SPR_EYE)
GLOW_ENEMY_SPRITE(fnWallSpacePirates_Init,    0,     (1u << 13) | (1u << 14) | (1u << 15), PSP_GLOW_SPR_EYE)
GLOW_ENEMY_SPRITE(fnNinjaSpacePirates_Init,   0,     (1u << 13) | (1u << 14) | (1u << 15), PSP_GLOW_SPR_EYE)

//GLOW_ENEMY_SPRITE_TILES(init, pmask, pvalue, lo, hi, colours, class) enemy-relative sprite tiles, only for instances whose parameter_1 matches the mask/value.
//Tile offsets are relative to that enemy's allocated VRAM tile base.

// Wrecked Ship spark enemy ($A8:E637): its 16 tiles use OBJ colours 1..5. The falling-spark trail is sprite object 30h,
// whose spritemaps use tiles $107..$10A; it exists only while this enemy species is in the room.
GLOW_ENEMY_SPRITE(fnWreckedShipSpark_Init, 0x10, 0x003Eu, PSP_GLOW_WRECKED_SPARK)
GLOW_SPRITE_IF(fnWreckedShipSpark_Init, 8, 0x107, 0x10A, 0xFFFEu, PSP_GLOW_WRECKED_SPARK)

// Koma face blocks ($A8:E82E): their four inner-glow colours are OBJ palette entries 9..C.
// Their spritemaps use tiles $100..$10B relative to the enemy's allocated tile base.
GLOW_ENEMY_SPRITE(fnBlueBrinstarFaceBlock_Init, 0x10, (1u << 9) | (1u << 10) | (1u << 11) | (1u << 12), PSP_GLOW_KOMA)

// Morph Ball Eye ($A8:E6BF): its four yellow/orange palette colours, 9..C. Its spritemaps use tiles $100..$10F and, for the mounted (wall) eyes
// and their sockets ($A8:9241..9363), $117, $11E and $11F too: 0x20 tiles, not 0x10.
GLOW_ENEMY_SPRITE(fnMorphBallEye_Init, 0x20, (1u << 9) | (1u << 10) | (1u << 11) | (1u << 12), PSP_GLOW_KOMA)

// The enemies' beams (enemy projectiles, bank $86; spritemaps bank $8D, mostly OBJ palette 5 with tiles shared with the explosions, which is why they
// are taken by the projectile and not by palette and tile). One line per definition; a shared one ($A17B) glows for every enemy that fires it.
GLOW_EPROJ(addr_stru_86A17B,                          0xFFFEu, PSP_GLOW_EPROJ_BEAM)  // pirate / Mother Brain laser ($A17B)
GLOW_EPROJ(addr_kEproj_MotherBrainBlueRingLasers,     0xFFFEu, PSP_GLOW_EPROJ_BEAM)  // Mother Brain's blue rings ($CB4B)
GLOW_EPROJ(addr_kEproj_MotherBrainDeathBeamCharging,  0xFFFEu, PSP_GLOW_EPROJ_BEAM)  // her hand beam, charging ($CB67)
GLOW_EPROJ(addr_kEproj_MotherBrainDeathBeamFired,     0xFFFEu, PSP_GLOW_EPROJ_BEAM)  // her hand beam, fired ($CB75)
GLOW_EPROJ(addr_kEproj_MotherBrainRainbowBeamCharging, 0xFFFEu, PSP_GLOW_EPROJ_BEAM) // her rainbow beam, charging ($CB83; the beam itself is HDMA, $88:E748)
GLOW_EPROJ(addr_kEproj_MotherBrainRainbowBeamExplosion, 0xFFFEu, PSP_GLOW_EPROJ_BEAM) // its explosions where it hits ($CBAD)
GLOW_EPROJ(addr_kEproj_WreckedShipRobotLaserUpLeft,   0xFFFEu, PSP_GLOW_EPROJ_BEAM)  // work robot lasers ($D2A6, $D2B4, $D2C2, $D2D0, $D2DE)
GLOW_EPROJ(addr_kEproj_WreckedShipRobotLaserHorizontal, 0xFFFEu, PSP_GLOW_EPROJ_BEAM)
GLOW_EPROJ(addr_kEproj_WreckedShipRobotLaserDownLeft, 0xFFFEu, PSP_GLOW_EPROJ_BEAM)
GLOW_EPROJ(addr_kEproj_WreckedShipRobotLaserUpRight,  0xFFFEu, PSP_GLOW_EPROJ_BEAM)
GLOW_EPROJ(addr_kEproj_WreckedShipRobotLaserDownRight, 0xFFFEu, PSP_GLOW_EPROJ_BEAM)
GLOW_EPROJ(addr_kEproj_GoldenTorizoEyeBeam,           0xFFFEu, PSP_GLOW_EPROJ_BEAM)  // Golden Torizo's eye beam ($B428)
GLOW_EPROJ(addr_kEproj_Sparks,                       0xFFFEu, PSP_GLOW_WRECKED_SPARK)  // falling Wrecked Ship sparks ($86:F498)
GLOW_EPROJ(addr_kEproj_BotwoonsSpit,                  0x001Eu, PSP_GLOW_SPR_EYE)  // Botwoon's spit ($EC48): palette 1, colours 1..4, tiles $1A8..$1AC
// Phantoon's blue phantom orbs: only the OAM written by these two projectile definitions glows. Colours 1..4 are the Phantoon sprite palette's coloured pixels; PSP_GLOW_SPR_EYE preserves their blue hue with a restrained glow.
GLOW_EPROJ(addr_kEproj_DestroyableFireballs,          0x001Eu, PSP_GLOW_ENEMY_FIRE_SOFT)  // Phantoon destroyable flames ($9C29)
GLOW_EPROJ(addr_kEproj_StartingFireballs,             0x001Eu, PSP_GLOW_ENEMY_FIRE_SOFT)  // Phantoon starting flames ($9C37)
// Norfair's fireballs (enemy projectiles, bank $86), glowing like the lava (all colours: the class's threshold drops the dark shades):
GLOW_EPROJ(addr_kEproj_LavaSeahorseFireball,          0xFFFEu, PSP_GLOW_ENEMY_FIRE)  // dragon's fireball ($B5CB)
GLOW_EPROJ(0x9E90,                                    0xFFFEu, PSP_GLOW_ENEMY_FIRE)  // alcoon's fireball ($9E90)
GLOW_EPROJ(addr_stru_86DFBC,                          0xFFFEu, PSP_GLOW_ENEMY_FIRE)  // namihe's fireball ($DFBC)
GLOW_EPROJ(addr_stru_86DFCA,                          0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // fune's fireball ($DFCA)
GLOW_EPROJ(addr_kEproj_LavaThrownByLavaman,           0xFFFEu, PSP_GLOW_ENEMY_FIRE)  // lava thrown by magdollite ($E0E0)
GLOW_EPROJ(addr_kEproj_NuclearWaffleBody,             0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // fire arc body ($BBC7)
GLOW_EPROJ(addr_stru_868F8F,                          0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // Crocomire's fireball ($8F8F, spritemaps $8D:802A..806C; its shot explosion too)
// The Tourian entrance statue (bank $86 $B79F..BACB): the colour of the boss being released is written to OBJ palette 7 colours 9..Ch ($86:B88E,
// $86:B91E: Phantoon yellow, Ridley red, Draygon blue, Kraid green) by the eye glow projectile. The eye glow (palette 7, every colour it uses), the soul that
// leaves the statue ($BA94, the departing ghost) and the base decoration's lights (colours 9..Ch of palette 7, the ones that take the boss's colour) glow
// in their own colour through PSP_GLOW_STATUE_EYE. Which pixels of the sprite sheet use colours 9..Ch is in the graphics, not the disassembly: if the
// base decoration glows too much or too little, change the colour bits of its line.
GLOW_EPROJ(addr_kEproj_TourianStatueEyeGlow,       0xFFFEu, PSP_GLOW_STATUE_EYE)  // eye glow ($BA6A)
GLOW_EPROJ(addr_kEproj_TourianStatueUnlockingParticle, 0xFFFEu, PSP_GLOW_STATUE_EYE)
GLOW_EPROJ(addr_kEproj_TourianStatueUnlockingParticleTail, 0xFFFEu, PSP_GLOW_STATUE_EYE)
GLOW_EPROJ(addr_kEproj_TourianStatueSoul,          0xFFFEu, PSP_GLOW_STATUE_EYE)  // the departing ghost ($BA94)
GLOW_EPROJ(addr_kEproj_TourianStatueBaseDecoration, 0x1E00u, PSP_GLOW_STATUE_EYE) // the base's coloured lights ($BABE): palette 7 colours 9..Ch
// Ridley's afterburn: the flames that spread along the floor where his fireball ($9634 / $9642, glowing through GLOW_SPRITE_IF above) lands (Ceres, and Mother Brain's bombs). Spritemaps $8D:80E6..8102, OBJ palette 5 tiles 0x5F 0x76 0x78 0x98 0x9E: explosion glow, like the other explosions.
GLOW_EPROJ(addr_stru_869650,                          0xFFFEu, PSP_GLOW_SPR_BOOM)  // horizontal afterburn, centre ($9650)
GLOW_EPROJ(0x965E,                                    0xFFFEu, PSP_GLOW_SPR_BOOM)  // vertical afterburn, centre ($965E)
GLOW_EPROJ(0x966C,                                    0xFFFEu, PSP_GLOW_SPR_BOOM)  // horizontal afterburn, right ($966C)
GLOW_EPROJ(0x967A,                                    0xFFFEu, PSP_GLOW_SPR_BOOM)  // horizontal afterburn, left ($967A)
GLOW_EPROJ(0x9688,                                    0xFFFEu, PSP_GLOW_SPR_BOOM)  // vertical afterburn, up ($9688)
GLOW_EPROJ(0x9696,                                    0xFFFEu, PSP_GLOW_SPR_BOOM)  // vertical afterburn, down ($9696)
// To glow something else, add a line: GLOW_SPRITE(5, first_tile, last_tile, (1u << 2) | (1u << 3), PSP_GLOW_SPRITES)
// or, for an enemy: GLOW_ENEMY_SPRITE(fn<Name>_Init, 0x40, 1u << 6, PSP_GLOW_SPRITES)

// Items: the orbs and chozo balls flash white (their instruction lists alternate blocks $C072..$C074, bank $84 $DFAF). Every item PLM's setup:
// the tanks (EE4D EE52 EE57 EE5C), the other items and chozo balls (EE64), and those behind a shot block (EE77 EE7C EE81 EE86 EE8E).
GLOW_PLM(fnsub_84EE4D, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE52, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE57, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE5C, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE64, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE77, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE7C, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE81, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE86, PSP_GLOW_ITEM)
GLOW_PLM(fnsub_84EE8E, PSP_GLOW_ITEM)

// Stationary elevator platform: PLM $B70B, instruction list $AFB6.
// Only the tube and lamp rectangles in psp_renderer.c kGlowElevator glow.
GLOW_PLM_LIST(0xAFB6, PSP_GLOW_ELEVATOR_TUBES)

// Moving and idle elevator platform: enemy $D73F, init $A3:94E6.
// Its two spritemaps ($A3:962F / $9645) use the platform's own graphics.
// Match only this enemy's allocated tiles, not other sprites sharing its palette.
+GLOW_ENEMY_SPRITE(fnElevator_Init, 0, 0xFFFEu, PSP_GLOW_ELEVATOR_MOVING)

// Map station, energy and missile recharge machines (the *Access PLMs are the invisible doorway blocks beside them)
GLOW_PLM(fnPlmSetup_B6D3_MapStation, PSP_GLOW_MAP_STATION)
GLOW_PLM(fnPlmSetup_PlmB6DF_EnergyStation, PSP_GLOW_STATION)
GLOW_PLM(fnPlmSetup_PlmB6EB_EnergyStation, PSP_GLOW_STATION)  // the missile machine (PLM B6EB); the setup is named after its neighbour

// Gates: the switch lamps. The gate trigger blocks (BTS 46h..4Dh, GLOW_GATES) and the gate shotblock PLMs ($C836 downwards, $C83A upwards:
// set up by $84:C6E0 and $84:C73A) are the coloured switches (blue left/right, red, green, yellow) that open and close a gate (PLMs $C826..
// $C832); the gate is not lit, only its lamp.
GLOW_GATES(PSP_GLOW_GATE)
// Gadora (the eye door; the red / green / grey door itself is the door's): the eye, PLM $DB48 (facing right) and $DB56 (facing left), setup $84:DA8C.
GLOW_PLM(fnPlmSetup_EyeDoorEye, PSP_GLOW_GADORA_EYE)
GLOW_PLM(fnPlmSetup_C836_DownwardsGateShootblock, PSP_GLOW_GATE)
GLOW_PLM(fnPlmSetup_C73A_UpwardsGateShootblock, PSP_GLOW_GATE)

// Draygon's cannons: once the shield is shot off

#define GLOW_DRAYGON_SPARK_RIGHT_(setup) \
  GLOW_PLM_DRAW(setup, 0xA02D, PSP_GLOW_DRAYGON_SPARK) \
  GLOW_PLM_DRAW(setup, 0xA03D, PSP_GLOW_DRAYGON_SPARK) \
  GLOW_PLM_DRAW(setup, 0xA04D, PSP_GLOW_DRAYGON_SPARK) \
  GLOW_PLM_DRAW(setup, 0xA05D, PSP_GLOW_DRAYGON_SPARK)

#define GLOW_DRAYGON_SPARK_LEFT_(setup) \
  GLOW_PLM_DRAW(setup, 0xA165, PSP_GLOW_DRAYGON_SPARK) \
  GLOW_PLM_DRAW(setup, 0xA179, PSP_GLOW_DRAYGON_SPARK) \
  GLOW_PLM_DRAW(setup, 0xA18D, PSP_GLOW_DRAYGON_SPARK) \
  GLOW_PLM_DRAW(setup, 0xA1A1, PSP_GLOW_DRAYGON_SPARK)

GLOW_DRAYGON_SPARK_RIGHT_(fnPlmSetup_DraygonCannon)
GLOW_DRAYGON_SPARK_RIGHT_(fnPlmSetup_DraygonCannonFacingRight)

GLOW_DRAYGON_SPARK_LEFT_(fnPlmSetup_DraygonCannon)
GLOW_DRAYGON_SPARK_LEFT_(fnPlmSetup_DraygonCannonFacingLeft)

#undef GLOW_DRAYGON_SPARK_RIGHT_
#undef GLOW_DRAYGON_SPARK_LEFT_

// Gates ($84:BC13..BC88; PLMs $C826 / $C82A downwards, $C82E / $C832 upwards): the housing's block is $C0D6 at rest (light off) and $C0D7 while the gate
// moves (light on, the orange oval): only the moving frames (draw instructions $A525 $A533 $A541 $A54F downwards, $A57D $A58F $A5A1 $A5B3 upwards) glow.
// The gate itself is not lit: only the coloured pixels of its blocks.
#define GLOW_GATE_MOVING_DOWN_(setup) \
  GLOW_PLM_DRAW(setup, 0xA525, PSP_GLOW_DOOR_LIGHT) \
  GLOW_PLM_DRAW(setup, 0xA533, PSP_GLOW_DOOR_LIGHT) \
  GLOW_PLM_DRAW(setup, 0xA541, PSP_GLOW_DOOR_LIGHT) \
  GLOW_PLM_DRAW(setup, 0xA54F, PSP_GLOW_DOOR_LIGHT)
#define GLOW_GATE_MOVING_UP_(setup) \
  GLOW_PLM_DRAW(setup, 0xA57D, PSP_GLOW_DOOR_LIGHT) \
  GLOW_PLM_DRAW(setup, 0xA58F, PSP_GLOW_DOOR_LIGHT) \
  GLOW_PLM_DRAW(setup, 0xA5A1, PSP_GLOW_DOOR_LIGHT) \
  GLOW_PLM_DRAW(setup, 0xA5B3, PSP_GLOW_DOOR_LIGHT)
GLOW_GATE_MOVING_DOWN_(fnPlmSetup_C82A_DownwardsClosedGate)
GLOW_GATE_MOVING_DOWN_(fnPlmSetup_C826_DownwardsOpenGate)
GLOW_GATE_MOVING_UP_(fnPlmSetup_C832_UpwardsClosedGate)
GLOW_GATE_MOVING_UP_(fnPlmSetup_C82E_UpwardsOpenGate)
#undef GLOW_GATE_MOVING_DOWN_
#undef GLOW_GATE_MOVING_UP_

// Save stations (PLM $B76F, setup $84:B5EE, instruction list $AFE8): only the saving animation ($AFFA) glows, its red and yellow lights (draw $9A9F,
// blocks $5A / $5C, every other 4 frames). The idle draw ($9A3F) and the $9A6F frames in between do not. 2 x 6 block box.
GLOW_PLM_DRAW(fnPlmSetup_B76F_SaveStation, 0x9A9F, PSP_GLOW_SAVE_FLASH)

// Samus coming back from a save: starting or loading a game puts her at the save station or on her ship (Samus command 9, $90:F23C) with the
// "Samus loading" palette FX ($8D:E1F4 power, $E1F8 varia, $E1FC gravity suit: lists $DB62..$DF93, about 4.5 s). It rewrites Samus's palette (OBJ palette 4)
// every 3 frames between the suit and a bright set where colours 4 (vivid green, cyan in the bright set), 5, 7, 8, 12 and 13 are the green / cyan energy.
// Only those colours glow, only while the FX is alive. Which sprite pixels use them is in Samus's graphics, not the disassembly: edit the colours here.
GLOW_SAMUS_LOADING(0x31B0u, PSP_GLOW_SAMUS_LOADING)

// Ceres Station's descending elevator pad: projectile $86:A387, spritemaps $8D:B1BA / B1D0.
// Tag only the OAM entries drawn by this projectile; do not match unrelated sprites sharing tiles $6C..$6E.
GLOW_EPROJ(addr_kEproj_CeresElevatorPad, 0xFFFEu, PSP_GLOW_CERES_PAD_MOVING)
// The same pad once it has arrived (Samus Y = $48): the pad sprite and the black concealer sprites ($A395, spritemap $8D:846D: tile $20, colour Fh,
// which is 0 at the Ceres start, $82:8130) delete themselves ($86:A34A..A35C) and the Mode 7 platform shows: the 4 tile map cells at VRAM word $060E =
// (14..17, 12), plane pixels 112..143 x 96..103, which $A6:F8F1 flips between light (68 69 69 78) and dark (8D 8E 8E 79) every other 2 frames. While the
// pad rides down the concealer is drawn over it (black), so the picture has nothing bright there and nothing glows.
// Mask the actual non-transparent pixels in this plane rectangle, rather than glowing the rotated screen-space bounding box.
GLOW_M7_RECT_COLOURS(0xDF45, 112, 96, 144, 104, 1, 0xFF, PSP_GLOW_CERES_PAD_REST)

// Ceres Station, the rotating elevator shaft (room $DF45, Mode 7: the plane is 1024 x 1024 pixels, 128 x 128 tiles).
// The yellow beacon below it: the "elevator beacon" palette animation ($A6:F871, every 8 frames) rewrites BG palette 2 colours 9..Eh = CGRAM $29..$2E.
// Mode 7 pixels are CGRAM indices, so the tiles that hold those colours are the beacon: found in VRAM, not in the disassembly.
// Only the beacon's own pixels: the plane rectangle (112,120)-(144,128), 4 x 1 tiles below the platform, and the colours $29..$2E in it. The
// rectangle is the beacon's place in the plane, not measured here: the renderer logs the pixels it finds ("glow: m7 mask ... hits=").
GLOW_M7_RECT_COLOURS(0xDF45, 112, 120, 144, 128, 0x29, 0x2E, PSP_GLOW_CERES_BEACON)
// The melted door of the escape (the door enemy at room (232, 631)): once CeresDoor_Func_6's explosions end it is Func_7, whose beacon animation ($A6:F850,
// BG palette 2 colours 9..Eh = CGRAM $29..$2E, the live log shows these entries pulsing and BG palette 5 colours 2..4 constant) is the pulse of the hot spot.
// Only while the door is in Func_7 (PspGlow_CeresDoorMeltOn, sm_84.c). The plane rectangle is the door's place, assuming plane pixels = room pixels as for the
// platform (the platform's rectangle above matches the room's); the renderer logs the pixels it finds ("glow: m7 mask ... hits="). Kept under 64 pixels a side.
GLOW_M7_RECT_COLOURS(0xDF45, 216, 612, 248, 652, 0x29, 0x2E, PSP_GLOW_CERES_DOOR_MELT)

// Enemy species that glow (formerly psp_glow_enemies.h). Same syntax as the GLOW_ENEMY_SPRITE entries above.
// span 0 = all of the enemy's own tiles. cols: bit n = OBJ palette colour n (0xFFFE = the whole sprite). Parts that are lights (eyes, small hot
// spots) use PSP_GLOW_SPR_EYE; bodies and large areas PSP_GLOW_ENEMY_BODY (psp_glow_classes.h). Names are the game's ($A0 enemy headers); the
// repo's routine names differ for some (viola = NorfairSlowFireball, dragon = LavaSeahorse, ...).
GLOW_ENEMY_SPRITE(fnFireGeyser_Init,               0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // fire pillar ($E07F)
GLOW_ENEMY_SPRITE(fnNuclearWaffle_Init,            0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // fire arc ($E0BF)
GLOW_ENEMY_SPRITE(fnBouncingGoofball_Init,         0, 0xFFFEu, PSP_GLOW_ENEMY_BODY)  // boyon ($CEBF)
GLOW_ENEMY_SPRITE(fnNorfairErraticFireball_Init,   0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // multiviola ($D1BF)
GLOW_ENEMY_SPRITE(fnNorfairSlowFireball_Init,      0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // viola ($DABF)
GLOW_ENEMY_ID_SPRITE(0xD13F,                       0, 0x01FEu, PSP_GLOW_ENEMY_FIRE)  // mella ($D13F; mellow $D0FF and memu $D17F share its init, so by ID): colours 1..8
GLOW_ENEMY_SPRITE(fnMochtroid_Init,                0, 0x1FFEu, PSP_GLOW_ENEMY_BODY)  // mochtroid ($D8FF): colours 1..C
GLOW_ENEMY_SPRITE(fnMetroid_Init,                  0, 0xE3FEu, PSP_GLOW_ENEMY_BODY)  // Metroid ($DD7F): all but colours A..C
GLOW_ENEMY_SPRITE(fnShitroid_Init,                 0, 0x01FEu, PSP_GLOW_ENEMY_BODY)  // Shitroid ($EEBF): colours 1..8
GLOW_ENEMY_SPRITE(fnShitroidInCutscene_Init,       0, 0x01FEu, PSP_GLOW_ENEMY_BODY)  // Shitroid in the cutscene ($ECBF)
GLOW_ENEMY_SPRITE(fnBotwoon_Init,                 0, 0x001Eu, PSP_GLOW_SPR_EYE)  // Botwoon ($F293): palette 7 eye colours 1..4
GLOW_ENEMY_SPRITE(fnBeetom_Init, 0, (1u << 9) | (1u << 13) | (1u << 15), PSP_GLOW_BEETOM_EYE)  // Beetom eye: red colours 9, D and F; drain-state gated in sm_84.c
GLOW_ENEMY_SPRITE(fnFireZoomer_Init,               0, 0x01FEu, PSP_GLOW_ENEMY_FIRE)  // sova ($DCBF): colours 1..8, the orange flame body / head (tiles 0..7, 16..23); colours 9..C are its feet (yellow, white, brown) and D..F the eyes: no glow
GLOW_ENEMY_SPRITE(fnFireflea_Init, 0, (1u << 1) | (1u << 2) | (1u << 5), PSP_GLOW_ENEMY_FLAME)  // Fireflea
GLOW_ENEMY_SPRITE(fnLavaquakeRocks_Init,           0, 0x3E00u, PSP_GLOW_ENEMY_FIRE_SOFT)  // polyp ($D1FF): colours 9..D
GLOW_ENEMY_SPRITE(fnRinka_Init,                    0, 0x3E00u, PSP_GLOW_EPROJ_BEAM)  // rinka ($D23F): colours 9..D
GLOW_ENEMY_SPRITE(fnNorfairLavaMan_Init,           0, 0x1E1Eu, PSP_GLOW_ENEMY_FIRE_SOFT)  // magdollite ($E83F): colours 1..4 and 9..C
GLOW_ENEMY_SPRITE(fnFastMovingSlowSinkingPlatform_Init, 0, 0x1E00u, PSP_GLOW_ENEMY_FIRE)  // tripper ($D7FF): its jet flame, colours 9..C
// Squeept rocket flame only: parameter_1 bit 15 identifies the flame instance.
// Its spritemaps use relative tiles $0D, $0E and $1C..$1E. Ordinary Squeept is excluded.
GLOW_ENEMY_SPRITE_TILES(fnNorfairLavajumpingEnemy_Init, 0x8000u, 0x8000u, 0x0D, 0x0E, 0x1E00u, PSP_GLOW_SQUEEPT_FLAME)
GLOW_ENEMY_SPRITE_TILES(fnNorfairLavajumpingEnemy_Init, 0x8000u, 0x8000u, 0x1C, 0x1E, 0x1E00u, PSP_GLOW_SQUEEPT_FLAME)
// Geruta ($D2FF): parameter_1 bit 15 identifies the separate flame helper.
// Match its OAM output, not the shared enemy graphics used by the body.
GLOW_ENEMY_OAM(0xD2FF, 0x8000u, 0x8000u, 0xE000u, PSP_GLOW_ENEMY_FLAME)
// The three rippers and the tripper share the jet flame of one tile sheet ($AE:C520, colours 9..C; only the palettes differ: gripper and tripper blue, ripper II and ripper yellow to red). A flame is tiny and already as bright as its own hue, so its glow is the class that lifts every colour of it
// (PSP_GLOW_ENEMY_FLAME), the dim steps of the flame included. Each species has its own init routine, so each needs its own line.
GLOW_ENEMY_SPRITE(fnGripper_Init,                  0, 0x1E00u, PSP_GLOW_ENEMY_FIRE)  // gripper ($D3FF)
GLOW_ENEMY_SPRITE(fnJetPowerRipper_Init,           0, 0x1E00u, PSP_GLOW_ENEMY_FIRE)  // ripper II ($D43F)
GLOW_ENEMY_SPRITE(fnRipper_Init,                   0, 0x1E00u, PSP_GLOW_ENEMY_FIRE)  // ripper ($D47F)
GLOW_ENEMY_SPRITE(fnKago_Init,                     0, 0x1E00u, PSP_GLOW_ENEMY_FIRE_SOFT)  // kago ($E7FF): colours 9..C, orange to red (01DF 001F 0018 000A), hue kept
GLOW_ENEMY_SPRITE(fnMaridiaFloater_Init,           0, 0xFE00u, PSP_GLOW_SPR_EYE)  // powamp ($E8BF): colours 9..F
GLOW_ENEMY_SPRITE(fnSporeSpawn_Init,               0, 0xE000u, PSP_GLOW_SPR_EYE)  // Spore Spawn ($DF3F $DF7F): colours D..F
GLOW_ENEMY_SPRITE(fnLavaSeahorse_Init,             0, 0xE000u, PSP_GLOW_SPR_EYE)  // dragon ($D4BF): colours D..F
GLOW_ENEMY_SPRITE(fnShaktool_Init,                 0, 0xE000u, PSP_GLOW_SPR_EYE)  // Shaktool ($F07F): colours D..F
GLOW_ENEMY_SPRITE(fnWalkingLavaSeahorse_Init,      0, 0xE000u, PSP_GLOW_SPR_EYE)  // alcoon ($E9BF, "falcoon"): colours D..F

// Bomb Torizo ($EEFF) and Golden Torizo ($EF7F; both init $AA:C87F, so by ID): the eyes (OBJ palette 1 colours C..E: orange for Bomb Torizo, cyan to blue for
// Golden) and the belly (colours 9..B, which the belly palette FX objects $8D:F759 / $F75D pulse, CGRAM $99..$9B). Only while that FX object is alive: it starts
// with the fight ($AA:B951 / $CAE2) and ends when the Torizo dies; before it the colours are the statue's dull ones. Palette 2 (the body's) does not glow.
GLOW_ENEMY_ID_PAL_FX_SPRITE(0xEEFF, 1, 0xF759u, 0, 0x7E00u, PSP_GLOW_TORIZO_FX)  // Bomb Torizo
GLOW_ENEMY_ID_PAL_FX_SPRITE(0xEF7F, 1, 0xF75Du, 0, 0x7E00u, PSP_GLOW_TORIZO_FX)  // Golden Torizo

#ifdef GLOW_LIST_ID_DEFAULTS_
#undef GLOW_ENEMY_ID_SPRITE
#undef GLOW_ENEMY_ID_PAL_FX_SPRITE
#undef GLOW_LIST_ID_DEFAULTS_
#endif
#ifdef GLOW_LIST_ENEMY_SPRITE_TILES_DEFAULTS_
#undef GLOW_ENEMY_SPRITE_TILES
#undef GLOW_LIST_ENEMY_SPRITE_TILES_DEFAULTS_
#endif
#ifdef GLOW_LIST_ENEMY_OAM_DEFAULTS_
#undef GLOW_ENEMY_OAM
#undef GLOW_LIST_ENEMY_OAM_DEFAULTS_
#endif