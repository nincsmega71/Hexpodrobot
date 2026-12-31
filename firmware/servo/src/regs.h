/*
 * Regisztertábla – lásd docs/lanc-protokoll.md
 * 0x00–0x27: beállítások (flash-be mentve), 0x28–0x41: futásidejű (RAM)
 * Többbájtos értékek little-endian sorrendűek.
 */
#ifndef REGS_H
#define REGS_H

#include <stdint.h>

/* Beállítások (EEPROM-terület) */
#define REG_MODEL           0x00  /* 2  R  */
#define REG_FW_VERSION      0x02  /* 1  R  */
#define REG_CHAIN_INDEX     0x05  /* 1  R  helye a láncban (0 = első), ENUM keret állítja */
#define REG_BAUD            0x06  /* 1  RW 0 = 1 Mbit/s, 1 = 500 kbit/s */
#define REG_MIN_ANGLE       0x08  /* 2  RW 0,1 fok, előjeles */
#define REG_MAX_ANGLE       0x0A  /* 2  RW */
#define REG_POT_ZERO        0x0C  /* 2  RW ADC-összeg (0..16368) a 0 foknál */
#define REG_DIRECTION       0x0E  /* 1  RW 0 / 1: a szög előjele (impulzus és pozíció) */
#define REG_PULSE_CENTER    0x10  /* 2  RW us, a 0 fokhoz tartozó impulzus */
#define REG_PULSE_SPAN      0x12  /* 2  RW us / 100 fok */
#define REG_PWM_FREQ        0x14  /* 2  RW Hz (50..333) */
#define REG_POT_REF         0x16  /* 1  RW 0 = abszolút, 1 = a szervótáphoz arányos */
#define REG_CURRENT_LIMIT   0x18  /* 2  RW mA */
#define REG_STALL_TIME      0x1A  /* 1  RW 10 ms egység: ennyi ideig tartó túláram = hiba */
#define REG_WATCHDOG        0x1B  /* 1  RW 10 ms egység, 0 = ki */
#define REG_POT_SCALE       0x1C  /* 2  RW 0,1 fok a teljes ADC-tartományra, ELŐJELES */
#define REG_EEPROM_END      0x28

/* Futásidejű (RAM-terület) */
#define REG_TORQUE_ENABLE   0x28  /* 1  RW 1 = impulzus kimegy */
#define REG_LED             0x29  /* 1  RW 1 = azonosító villogás */
#define REG_GOAL_POS        0x2A  /* 2  RW 0,1 fok */
#define REG_MOVE_TIME       0x2C  /* 2  RW ms, 0 = azonnal */
#define REG_MAX_SPEED       0x2E  /* 2  RW fok/s, 0 = korlátlan */
#define REG_PULSE_OUT       0x30  /* 2  R  a kiadott impulzus, us (diagnosztika) */
#define REG_POT_RAW         0x32  /* 2  R  a potméter ADC-összege (kalibráláshoz) */
#define REG_PRESENT_POS     0x38  /* 2  R  0,1 fok (potméterből) */
#define REG_PRESENT_SPEED   0x3A  /* 2  R  fok/s */
#define REG_PRESENT_CURRENT 0x3C  /* 2  R  mA */
#define REG_VOLTAGE         0x3E  /* 1  R  szervótáp, 0,1 V */
#define REG_TEMPERATURE     0x3F  /* 1  R  0 (nincs mérés) */
#define REG_ERROR           0x40  /* 1  R  hibabitek */
#define REG_MOVING          0x41  /* 1  R  0 / 1 */
#define REG_COUNT           0x42

/* Hibabitek */
#define ERR_VOLTAGE         (1u << 0)
#define ERR_ANGLE_LIMIT     (1u << 1)
#define ERR_OVERHEAT        (1u << 2)   /* ebben a változatban nem használt */
#define ERR_RANGE           (1u << 3)
#define ERR_CHECKSUM        (1u << 4)
#define ERR_OVERLOAD        (1u << 5)   /* túláram vagy elakadás a beállított ideig */
#define ERR_INSTRUCTION     (1u << 6)
#define ERR_DRIVER          (1u << 7)   /* lejárt watchdog */

/* Figyelmeztetés-bitek (nem állítják le a nyomatékot, sárga LED) */
#define WARN_VOLTAGE        (1u << 0)   /* 5,6 V alatt */
#define WARN_CURRENT        (1u << 1)   /* az áramkorlát 80%-a felett */
#define WARN_ANGLE          (1u << 2)   /* a célpozíció a szöghatárra lett vágva */

/* A nyomatékot kikapcsoló hibák */
#define ERR_TORQUE_OFF_MASK (ERR_VOLTAGE | ERR_OVERHEAT | ERR_OVERLOAD | ERR_DRIVER)

extern volatile uint8_t regs[REG_COUNT];

void     regs_defaults(void);
void     regs_load(void);         /* flash -> regs, ha érvényes */
void     regs_save(void);         /* regs (0x00..0x27) -> flash */
uint8_t  regs_write(uint8_t addr, const uint8_t *d, uint8_t n); /* 0 = rendben, egyébként hibabit */
uint16_t regs_get16(uint8_t addr);
void     regs_set16(uint8_t addr, uint16_t v);
uint8_t  regs_writable(uint8_t addr, uint8_t len, uint8_t torque_on);

#endif
