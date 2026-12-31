/*
 * RGB állapot-LED (közös anód). Prioritás szerint, felülről lefelé:
 *
 *   Fehér villog (4 Hz)   azonosítás (MOVE flag bit1 vagy LED regiszter)
 *   Piros folyamatos      leállító hiba (túlterhelés/elakadás, tápfeszültség, watchdog)
 *   Piros villog (2 Hz)   200 ms óta nincs keret, vagy hibás volt az utolsó keret
 *   Lila                  beállítás: REG keret érte ezt a modult az utolsó 1 s-ban
 *   Sárga                 figyelmeztetés (szervótáp 5,6 V alatt, áram a korlát 80%-a felett, szöghatár)
 *   Zöld folyamatos       kapja a kereteket, nyomaték bekapcsolva
 *   Zöld pulzál (2 s)     kapja a kereteket, nyomaték kikapcsolva
 *   Kék villog (1 Hz)     bekapcsolás óta még nem jött keret
 */
#include "config.h"
#include "regs.h"
#include "hw.h"
#include "control.h"
#include "chain.h"
#include "led.h"

static uint16_t t;

void led_tick(void)
{
    t = (uint16_t)((t + 1) % 2000);
    uint8_t  r = 0, b = 0;
    uint16_t g = 0;

    if (chain_identify || regs[REG_LED]) {
        uint8_t on = (t % 250) < 125;
        r = b = on; g = on ? LED_GREEN_FULL : 0;
    } else if (control_err_latched) {
        r = 1;
    } else if (chain_frames_seen && (control_frame_idle_ms > CHAIN_NOFRAME_MS || chain_last_bad)) {
        r = (t % 500) < 250;
    } else if (chain_config_ms < 1000) {
        r = 1; b = 1;
    } else if (!chain_frames_seen) {
        b = (t % 1000) < 150;
    } else if (control_warn) {
        r = 1; g = LED_GREEN_FULL;
    } else if (regs[REG_TORQUE_ENABLE]) {
        g = LED_GREEN_FULL;
    } else {
        /* „lélegzés”: háromszögjel négyzetesen, hogy egyenletesnek lássa a szem */
        uint32_t x = t < 1000 ? t : 2000 - t;          /* 0..1000 */
        g = (uint16_t)(x * x / 1000 * LED_GREEN_FULL / 1000);
    }
    led_rgb(r, g, b);
}
