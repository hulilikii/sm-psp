// Enemy species that glow, included by sm_84.c after psp_glow_list.h (same syntax as its GLOW_ENEMY_SPRITE entries).
// span 0 = all of the enemy's own tiles. cols: bit n = OBJ palette colour n (0xFFFE = the whole sprite). Parts that are lights (eyes, small hot
// spots) use PSP_GLOW_SPR_EYE; bodies and large areas PSP_GLOW_ENEMY_BODY (psp_glow_classes.h). Names are the game's ($A0 enemy headers); the
// repo's routine names differ for some (viola = NorfairSlowFireball, dragon = LavaSeahorse, ...).
GLOW_ENEMY_SPRITE(fnFireGeyser_Init,               0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE)  // fire pillar ($E07F)
GLOW_ENEMY_SPRITE(fnNuclearWaffle_Init,            0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE)  // fire arc ($E0BF)
GLOW_ENEMY_SPRITE(fnBouncingGoofball_Init,         0, 0xFFFEu, PSP_GLOW_ENEMY_BODY)  // boyon ($CEBF)
GLOW_ENEMY_SPRITE(fnNorfairErraticFireball_Init,   0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // multiviola ($D1BF)
GLOW_ENEMY_SPRITE(fnNorfairSlowFireball_Init,      0, 0xFFFEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // viola ($DABF)
GLOW_ENEMY_ID_SPRITE(0xD13F,                       0, 0x01FEu, PSP_GLOW_ENEMY_BODY)  // mella ($D13F; mellow $D0FF and memu $D17F share its init, so by ID): colours 1..8
GLOW_ENEMY_SPRITE(fnMochtroid_Init,                0, 0x1FFEu, PSP_GLOW_ENEMY_BODY)  // mochtroid ($D8FF): colours 1..C
GLOW_ENEMY_SPRITE(fnMetroid_Init,                  0, 0xE3FEu, PSP_GLOW_ENEMY_BODY)  // Metroid ($DD7F): all but colours A..C
GLOW_ENEMY_SPRITE(fnShitroid_Init,                 0, 0x01FEu, PSP_GLOW_ENEMY_BODY)  // Shitroid ($EEBF): colours 1..8
GLOW_ENEMY_SPRITE(fnShitroidInCutscene_Init,       0, 0x01FEu, PSP_GLOW_ENEMY_BODY)  // Shitroid in the cutscene ($ECBF)
GLOW_ENEMY_SPRITE(fnPhantoon_Init,                 0, 0x001Eu, PSP_GLOW_ENEMY_BODY)  // Phantoon body ($E4BF): colours 1..4
GLOW_ENEMY_SPRITE(fnPhantoon2_Init,                0, 0x001Eu, PSP_GLOW_ENEMY_BODY)  // Phantoon eye / tentacles / mouth ($E4FF $E53F $E57F): colours 1..4
GLOW_ENEMY_SPRITE(fnBotwoon_Init,                  0, 0x001Eu, PSP_GLOW_ENEMY_BODY)  // Botwoon ($F293): colours 1..4
GLOW_ENEMY_SPRITE(fnFireZoomer_Init,               0, 0x01FEu, PSP_GLOW_ENEMY_FIRE_SOFT)  // sova ($DCBF): colours 1..8, the orange flame body / head (tiles 0..7, 16..23); colours 9..C are its feet (yellow, white, brown) and D..F the eyes: no glow
GLOW_ENEMY_SPRITE(fnLavaquakeRocks_Init,           0, 0x3E00u, PSP_GLOW_ENEMY_FIRE)  // polyp ($D1FF): colours 9..D
GLOW_ENEMY_SPRITE(fnRinka_Init,                    0, 0x3E00u, PSP_GLOW_ENEMY_BODY)  // rinka ($D23F): colours 9..D
GLOW_ENEMY_SPRITE(fnNorfairLavaMan_Init,           0, 0x1E1Eu, PSP_GLOW_ENEMY_FIRE)  // magdollite ($E83F): colours 1..4 and 9..C
GLOW_ENEMY_SPRITE(fnFastMovingSlowSinkingPlatform_Init, 0, 0x1E00u, PSP_GLOW_ENEMY_FIRE_SOFT)  // tripper ($D7FF): colours 9..C
GLOW_ENEMY_SPRITE(fnNorfairLavajumpingEnemy_Init,  0, 0x1E00u, PSP_GLOW_ENEMY_FIRE)  // squeept ($D2BF): colours 9..C
// The three rippers share one 32 tile sheet ($AE:C520) and its flame colours 9..C; only their palettes differ (gripper blue, ripper II and ripper
// yellow to red). Each has its own init routine, so each needs its own line; all glow like the tripper.
GLOW_ENEMY_SPRITE(fnGripper_Init,                  0, 0x1E00u, PSP_GLOW_ENEMY_FIRE_SOFT)  // gripper ($D3FF): colours 9..C
GLOW_ENEMY_SPRITE(fnJetPowerRipper_Init,           0, 0x1E00u, PSP_GLOW_ENEMY_FIRE_SOFT)  // ripper II ($D43F): colours 9..C, a yellow to dark red flame (palette $A2:E2C0): the soft class (gain 160) leaves it too dim against Norfair's orange; the fire class
GLOW_ENEMY_SPRITE(fnRipper_Init,                   0, 0x1E00u, PSP_GLOW_ENEMY_FIRE_SOFT)  // ripper ($D47F): colours 9..C
GLOW_ENEMY_SPRITE(fnFune_Init,                     0, 0x1E00u, PSP_GLOW_SPR_EYE)  // fune / namihe ($E6FF $E73F): colours 9..C
GLOW_ENEMY_SPRITE(fnKago_Init,                     0, 0x1E00u, PSP_GLOW_ENEMY_FIRE_SOFT)  // kago ($E7FF): colours 9..C, orange to red (01DF 001F 0018 000A), hue kept
GLOW_ENEMY_SPRITE(fnMaridiaFloater_Init,           0, 0xFE00u, PSP_GLOW_SPR_EYE)  // powamp ($E8BF): colours 9..F
GLOW_ENEMY_SPRITE(fnSporeSpawn_Init,               0, 0xE000u, PSP_GLOW_SPR_EYE)  // Spore Spawn ($DF3F $DF7F): colours D..F
GLOW_ENEMY_SPRITE(fnLavaSeahorse_Init,             0, 0xE000u, PSP_GLOW_SPR_EYE)  // dragon ($D4BF): colours D..F
GLOW_ENEMY_SPRITE(fnNorfairRio_Init,               0, 0xE000u, PSP_GLOW_SPR_EYE)  // geruta ($D2FF): colours D..F
GLOW_ENEMY_SPRITE(fnShaktool_Init,                 0, 0xE000u, PSP_GLOW_SPR_EYE)  // Shaktool ($F07F): colours D..F
GLOW_ENEMY_SPRITE(fnWalkingLavaSeahorse_Init,      0, 0xE000u, PSP_GLOW_SPR_EYE)  // alcoon ($E9BF, "falcoon"): colours D..F

// Bomb Torizo ($EEFF) and Golden Torizo ($EF7F; both init $AA:C87F, so by ID): the eyes (OBJ palette 1 colours C..E: orange for Bomb Torizo, cyan to blue for
// Golden) and the belly (colours 9..B, which the belly palette FX objects $8D:F759 / $F75D pulse, CGRAM $99..$9B). Only while that FX object is alive: it starts
// with the fight ($AA:B951 / $CAE2) and ends when the Torizo dies; before it the colours are the statue's dull ones. Palette 2 (the body's) does not glow.
GLOW_ENEMY_ID_PAL_FX_SPRITE(0xEEFF, 1, 0xF759u, 0, 0x7E00u, PSP_GLOW_TORIZO_FX)  // Bomb Torizo
GLOW_ENEMY_ID_PAL_FX_SPRITE(0xEF7F, 1, 0xF75Du, 0, 0x7E00u, PSP_GLOW_TORIZO_FX)  // Golden Torizo
