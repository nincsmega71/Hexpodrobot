/*
 * Hexpodrobot – lánc-kiegészítő modul gyári szervóhoz (3. változat)
 * MCU: CH32V003F4U6 (QFN-20), 48 MHz HSI
 *
 * A gyári szervó elektronikája változatlan marad. A modul:
 *   - szervó-PWM-et ad a gyári jelbemenetre,
 *   - visszaméri a potméter csúszkáját (pozíció) és a söntön a szervó áramát,
 *   - láncban kommunikál (docs/lanc-protokoll.md), RGB LED-del jelez.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

/* ---- Firmware azonosító ------------------------------------------------ */
#define FW_VERSION          0x03
#define MODEL_DS3218        0x0301
#define MODEL_MG996R        0x0302
#ifndef MODEL_NUMBER
#define MODEL_NUMBER        MODEL_DS3218   /* platformio.ini-ben felülírható */
#endif

/* ---- Lábkiosztás (port, QFN-20 lábszám) – hardware/servo-board ----------- */
/* PD6  (20) USART1_RX  <- DATA BE (az előző modultól / vezérlőtől)          */
/* PD5  (19) USART1_TX  -> DATA KI (a következő modulhoz)                    */
/* PC3  (10) TIM1_CH3   -> szervó jel (gyári bemenet)                        */
/* PA2  (3)  OPP0       <- sönt (szervó GND oldal), RC szűrőn át             */
/* PA1  (2)  OPN0       <- erősítés-visszacsatolás (Rf / Rg)                 */
/* PD4  (18) OPO + ADC7 -> áramjel                                           */
/* PC4  (11) ADC2       <- potméter csúszka, 100k/100k osztón át             */
/* PD2  (16) ADC3       <- szervótáp-osztó (100k / 47k)                      */
/* PC5  (12) GPIO       -> RGB LED kék                                       */
/* PD3  (17) TIM2_CH2   -> RGB LED zöld (PWM, pulzálás)                      */
/* PC6  (13) GPIO       -> RGB LED piros                                     */

/* ---- Szervó-PWM ----------------------------------------------------------- */
#define SERVO_TICK_HZ       1000000UL   /* TIM1: 1 us felbontás */
#define PULSE_MIN_US        500
#define PULSE_MAX_US        2500

/* ---- Szabályzási ciklus ------------------------------------------------- */
#define CONTROL_HZ          1000

/* ---- ADC ---------------------------------------------------------------- */
#define ADC_CH_COUNT        3
#define ADC_OVERSAMPLE      16
#define ADC_FULL_SUM        (1023UL * ADC_OVERSAMPLE)  /* 16368 */
#define VREF_MV             3300

/* Áram: sönt 0,05 Ohm, erősítés 1 + 100k/10k = 11 -> 0,55 V/A */
#define CUR_MV_PER_A        550

/* Szervótáp-osztó: Vs = Vadc * (R1 + R2) / R2 */
#define VS_R1_KOHM          100
#define VS_R2_KOHM          47
/* Potméter-osztó: 100k / 100k (a csúszka feszültségét felezi) */

/* A szervótáp ADC-összege 6,0 V-nál (arányos potméter-méréshez) */
#define VS_REF_SUM          ((uint32_t)(6000UL * VS_R2_KOHM / (VS_R1_KOHM + VS_R2_KOHM)) * ADC_FULL_SUM / VREF_MV)

/* ---- Védelmek ----------------------------------------------------------- */
#define VS_MIN_X10          48          /* 4,8 V  */
#define VS_MAX_X10          74          /* 7,4 V (DS3218 max. 6,8 V, MG996R 7,2 V) */
#define VS_WARN_X10         56          /* 5,6 V alatt figyelmeztetés */

/* ---- Flash (beállítások) ------------------------------------------------ */
#define SETTINGS_FLASH_ADDR 0x08003C00UL
#define SETTINGS_MAGIC      0xB5E3

/* ---- Lánc --------------------------------------------------------------- */
#define CHAIN_SYNC          0xA5
#define CHAIN_BAUD          1000000
#define CHAIN_FRAME_TIMEOUT_MS 2
#define CHAIN_NOFRAME_MS    200

/* ---- Állapot-LED -------------------------------------------------------- */
#define LED_GREEN_FULL      700         /* zöld PWM max. (0..999) */

#endif
