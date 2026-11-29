/* MM SOUNDS: the VOX words, Latin, in six banks of nine. SAY (core/voice/say) sings each from its name, read as Latin
 * is read in church: no samples are stored. */
#pragma once
#include <stdint.h>
#define VOX_FS 6000u
#define VOX_NWORDS 54u
#define VOX_NBANKS 6u
static const char *const VOX_BANK_NAME[VOX_NBANKS] = {"MASS", "HOURS", "HELL", "BEASTS", "SAINTS", "COUNT"};
static const char *const VOX_WORD_NAME[VOX_NWORDS] = {
    "KYRIE",
    "ELEISON",
    "CHRISTE",
    "GLORIA",
    "SANCTUS",
    "BENEDICTUS",
    "AGNUS DEI",
    "CREDO",
    "AMEN",
    "ALLELUIA",
    "HOSANNA",
    "DOMINE",
    "DEUS",
    "PATER",
    "AVE",
    "MARIA",
    "LAUDATE",
    "OREMUS",
    "DIES IRAE",
    "MORS",
    "INFERNUM",
    "DIABOLUS",
    "IGNIS",
    "TENEBRAE",
    "LACRIMOSA",
    "REQUIEM",
    "MISERERE",
    "DRACO",
    "LEO",
    "BASILISCUS",
    "GRYPHUS",
    "SIRENA",
    "CENTAURUS",
    "UNICORNIS",
    "SERPENS",
    "PHOENIX",
    "SANCTE",
    "MICHAEL",
    "GEORGIUS",
    "PETRUS",
    "PAULUS",
    "IOHANNES",
    "MARTINUS",
    "BENEDICTE",
    "SPIRITUS",
    "UNUS",
    "DUO",
    "TRES",
    "QUATTUOR",
    "QUINQUE",
    "SEX",
    "SEPTEM",
    "OCTO",
    "NOVEM",
};
static const uint8_t VOX_WORD_BANK[VOX_NWORDS] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5};
#define VOX_W_KYRIE 0u
#define VOX_W_ELEISON 1u
#define VOX_W_CHRISTE 2u
#define VOX_W_GLORIA 3u
#define VOX_W_SANCTUS 4u
#define VOX_W_BENEDICTUS 5u
#define VOX_W_AGNUS_DEI 6u
#define VOX_W_CREDO 7u
#define VOX_W_AMEN 8u
#define VOX_W_ALLELUIA 9u
#define VOX_W_HOSANNA 10u
#define VOX_W_DOMINE 11u
#define VOX_W_DEUS 12u
#define VOX_W_PATER 13u
#define VOX_W_AVE 14u
#define VOX_W_MARIA 15u
#define VOX_W_LAUDATE 16u
#define VOX_W_OREMUS 17u
#define VOX_W_DIES_IRAE 18u
#define VOX_W_MORS 19u
#define VOX_W_INFERNUM 20u
#define VOX_W_DIABOLUS 21u
#define VOX_W_IGNIS 22u
#define VOX_W_TENEBRAE 23u
#define VOX_W_LACRIMOSA 24u
#define VOX_W_REQUIEM 25u
#define VOX_W_MISERERE 26u
#define VOX_W_DRACO 27u
#define VOX_W_LEO 28u
#define VOX_W_BASILISCUS 29u
#define VOX_W_GRYPHUS 30u
#define VOX_W_SIRENA 31u
#define VOX_W_CENTAURUS 32u
#define VOX_W_UNICORNIS 33u
#define VOX_W_SERPENS 34u
#define VOX_W_PHOENIX 35u
#define VOX_W_SANCTE 36u
#define VOX_W_MICHAEL 37u
#define VOX_W_GEORGIUS 38u
#define VOX_W_PETRUS 39u
#define VOX_W_PAULUS 40u
#define VOX_W_IOHANNES 41u
#define VOX_W_MARTINUS 42u
#define VOX_W_BENEDICTE 43u
#define VOX_W_SPIRITUS 44u
#define VOX_W_UNUS 45u
#define VOX_W_DUO 46u
#define VOX_W_TRES 47u
#define VOX_W_QUATTUOR 48u
#define VOX_W_QUINQUE 49u
#define VOX_W_SEX 50u
#define VOX_W_SEPTEM 51u
#define VOX_W_OCTO 52u
#define VOX_W_NOVEM 53u
