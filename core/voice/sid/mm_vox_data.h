/* MM SOUNDS: the VOX words' names and banks. Their sound comes from SAY (core/voice/say), which renders nothing until
 * the formant chant (phase 4) replaces the base's speech engine and these words. */
#pragma once
#include <stdint.h>
#define VOX_FS 6000u
#define VOX_NWORDS 54u
#define VOX_NBANKS 6u
static const char *const VOX_BANK_NAME[VOX_NBANKS] = {"SPY", "LAB", "DOOM", "COUNT", "EVIL", "SYS"};
static const char *const VOX_WORD_NAME[VOX_NWORDS] = {
    "INTRUDER",
    "ALERT",
    "WARNING",
    "DANGER",
    "SECURITY",
    "AGENT",
    "ENEMY",
    "TARGET",
    "MISSION",
    "ESCAPE",
    "COMPUTER",
    "SYSTEM",
    "ERROR",
    "ACCESS",
    "DENIED",
    "GRANTED",
    "PASSWORD",
    "TERMINAL",
    "PROGRAM",
    "DATA",
    "DESTROY",
    "LASER",
    "POWER",
    "OVERLOAD",
    "ACTIVATE",
    "LAUNCH",
    "COUNTDOWN",
    "SELF DESTRUCT",
    "ROBOT",
    "ATTACK",
    "ZERO",
    "ONE",
    "TWO",
    "THREE",
    "FOUR",
    "FIVE",
    "SIX",
    "SEVEN",
    "EIGHT",
    "NINE",
    "TEN",
    "EVIL",
    "VILLAIN",
    "HA HA HA",
    "WELCOME",
    "GOODBYE",
    "HELLO",
    "YES",
    "NO",
    "FOOLS",
    "OBEY",
    "SAVED",
    "LOADED",
    "DELETED",
};
static const uint8_t VOX_WORD_BANK[VOX_NWORDS] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5};
/* (MM SOUNDS: SAM speaks the words on the unit from VOX_WORD_PHON; their samples as rendered offline are no longer
 * built in: 89 KB of flash. -DEG_VOX_STORED keeps them for a comparison) */
#ifdef MM_VOX_STORED
#endif
#define VOX_W_INTRUDER 0u
#define VOX_W_ALERT 1u
#define VOX_W_WARNING 2u
#define VOX_W_DANGER 3u
#define VOX_W_SECURITY 4u
#define VOX_W_AGENT 5u
#define VOX_W_ENEMY 6u
#define VOX_W_TARGET 7u
#define VOX_W_MISSION 8u
#define VOX_W_ESCAPE 9u
#define VOX_W_COMPUTER 10u
#define VOX_W_SYSTEM 11u
#define VOX_W_ERROR 12u
#define VOX_W_ACCESS 13u
#define VOX_W_DENIED 14u
#define VOX_W_GRANTED 15u
#define VOX_W_PASSWORD 16u
#define VOX_W_TERMINAL 17u
#define VOX_W_PROGRAM 18u
#define VOX_W_DATA 19u
#define VOX_W_DESTROY 20u
#define VOX_W_LASER 21u
#define VOX_W_POWER 22u
#define VOX_W_OVERLOAD 23u
#define VOX_W_ACTIVATE 24u
#define VOX_W_LAUNCH 25u
#define VOX_W_COUNTDOWN 26u
#define VOX_W_SELF_DESTRUCT 27u
#define VOX_W_ROBOT 28u
#define VOX_W_ATTACK 29u
#define VOX_W_ZERO 30u
#define VOX_W_ONE 31u
#define VOX_W_TWO 32u
#define VOX_W_THREE 33u
#define VOX_W_FOUR 34u
#define VOX_W_FIVE 35u
#define VOX_W_SIX 36u
#define VOX_W_SEVEN 37u
#define VOX_W_EIGHT 38u
#define VOX_W_NINE 39u
#define VOX_W_TEN 40u
#define VOX_W_EVIL 41u
#define VOX_W_VILLAIN 42u
#define VOX_W_HA_HA_HA 43u
#define VOX_W_WELCOME 44u
#define VOX_W_GOODBYE 45u
#define VOX_W_HELLO 46u
#define VOX_W_YES 47u
#define VOX_W_NO 48u
#define VOX_W_FOOLS 49u
#define VOX_W_OBEY 50u
#define VOX_W_SAVED 51u
#define VOX_W_LOADED 52u
#define VOX_W_DELETED 53u
