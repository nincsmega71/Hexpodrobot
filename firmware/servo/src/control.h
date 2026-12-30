#ifndef CONTROL_H
#define CONTROL_H

#include <stdint.h>

extern volatile uint8_t  control_goal_changed;   /* új cél jött: pálya újraszámolása */
extern volatile uint16_t control_frame_idle_ms;  /* mióta nem jött érvényes keret */
extern volatile uint8_t  control_err_latched;    /* nyomatékot leállító hibák */
extern volatile uint8_t  control_warn;           /* figyelmeztetés-bitek (WARN_*) */
extern volatile uint8_t  control_save_pending;   /* beállítás változott, flash-mentés kell */

void control_clear_errors(void);

#endif
