#ifndef CHAIN_H
#define CHAIN_H

#include <stdint.h>

/* Kerettípusok */
#define FRAME_MOVE   0x01   /* parancs minden modulnak, állapot vissza mindenkitől */
#define FRAME_REG    0x02   /* regiszter olvasás/írás egy modulon (HOP szerint) */
#define FRAME_ENUM   0x03   /* felsorolás: minden modul eggyel növeli a számlálót */

#define MOVE_CMD_LEN   5    /* flags, célpozíció (2), mozgásidő (2) */
#define MOVE_STAT_LEN  8    /* pozíció (2), áram (2), feszültség, hőm., hiba, info */
#define REG_MAX_LEN    32

/* MOVE parancs flag-bitek */
#define MF_TORQUE      0x01
#define MF_IDENTIFY    0x02
#define MF_CLEAR_ERR   0x04

/* Állapot info-bitek */
#define SI_MOVING      0x01
#define SI_TORQUE      0x02
#define SI_PREV_BAD    0x04   /* az előző bejövő keret ellenőrzőösszege hibás volt */
#define SI_WARN        0x08
#define SI_NO_CMD      0x10   /* ebben a keretben nem jutott parancs erre a modulra */

/* HOP különleges értékek a REG keretben */
#define HOP_DONE       0xFF
#define HOP_ALL        0xFE   /* írás minden modulra */

extern volatile uint8_t  chain_frames_seen;
extern volatile uint8_t  chain_last_bad;
extern volatile uint8_t  chain_identify;
extern volatile uint16_t chain_config_ms;

void chain_init(void);
void chain_tick_1ms(void);   /* control.c hívja */

#endif
