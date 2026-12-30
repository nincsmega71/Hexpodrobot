/*
 * Hexpodrobot – lánc-szervó firmware, főprogram
 * CH32V003F4U6 + DRV8876RGT
 */
#include "ch32v00x.h"
#include "config.h"
#include "regs.h"
#include "hw.h"
#include "chain.h"
#include "control.h"

int main(void)
{
    SystemCoreClockUpdate();

    regs_load();
    hw_init();
    chain_init();

    uint32_t save_wait = 0;

    while (1) {
        /* Beállítások mentése: csak kikapcsolt nyomatéknál és 50 ms keret-csend után,
           mert a flash törlése alatt a megszakítások le vannak tiltva. */
        if (control_save_pending && !regs[REG_TORQUE_ENABLE] && control_frame_idle_ms > 50) {
            if (++save_wait > 1000) {
                control_save_pending = 0;
                regs_save();
                save_wait = 0;
            }
        } else {
            save_wait = 0;
        }
        __WFI();   /* alvás a következő megszakításig */
    }
}
