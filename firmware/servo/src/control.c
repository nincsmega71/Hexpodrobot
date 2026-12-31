/*
 * 1 kHz-es ciklus (TIM2 megszakítás) – kiegészítő modul gyári szervóhoz
 *  - mérés: potméter (pozíció), sönt (áram), szervótáp
 *  - pálya: célpozíció felé mozgásidő vagy max. sebesség szerint
 *  - kimenet: szervó-impulzus a gyári bemenetre (a szabályzást a gyári panel végzi)
 *  - védelmek: tápfeszültség, túláram / elakadás, lánc-watchdog
 *
 * Egységek: pozíció 0,1 fok, áram mA, feszültség 0,1 V, impulzus us.
 */
#include "ch32v00x.h"
#include "config.h"
#include "regs.h"
#include "hw.h"
#include "control.h"
#include "led.h"
#include "chain.h"

volatile uint8_t  control_goal_changed  = 0;
volatile uint16_t control_frame_idle_ms = 0xFFFF;
volatile uint8_t  control_err_latched   = 0;
volatile uint8_t  control_warn          = 0;
volatile uint8_t  control_save_pending  = 0;

static int32_t  sp_q16;          /* aktuális alapjel, 0,1 fok << 16 */
static int32_t  step_q16;        /* lépés ms-onként, 0 = ugrás */
static int16_t  pos_hist[10];
static uint8_t  hist_i;
static uint16_t overload_ms;
static uint8_t  torque_was_on;
static uint16_t pwm_freq_now;

void control_clear_errors(void)
{
    control_err_latched = 0;
    overload_ms = 0;
}

static int32_t clamp(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static void control_step(void)
{
    /* ---- mérés ---- */
    uint32_t vs_sum  = adc_sum(ADC_IDX_VS);
    uint32_t pot_sum = adc_sum(ADC_IDX_POT);
    if (regs[REG_POT_REF] && vs_sum > 100)                 /* a gyári panel a tápról hajtja a potmétert */
        pot_sum = pot_sum * VS_REF_SUM / vs_sum;
    regs_set16(REG_POT_RAW, (uint16_t)pot_sum);

    uint8_t dir   = regs[REG_DIRECTION];
    int32_t zero  = regs_get16(REG_POT_ZERO);
    int32_t scale = (int16_t)regs_get16(REG_POT_SCALE);
    int32_t pos   = ((int32_t)pot_sum - zero) * scale / (int32_t)ADC_FULL_SUM;
    if (dir) pos = -pos;

    uint32_t cur_mv  = adc_sum(ADC_IDX_CUR) * VREF_MV / ADC_FULL_SUM;
    int32_t  cur_ma  = (int32_t)(cur_mv * 1000UL / CUR_MV_PER_A);
    uint32_t vs_mv   = vs_sum * VREF_MV / ADC_FULL_SUM * (VS_R1_KOHM + VS_R2_KOHM) / VS_R2_KOHM;
    uint8_t  vs_x10  = (uint8_t)(vs_mv / 100);

    int16_t old = pos_hist[hist_i];
    pos_hist[hist_i] = (int16_t)pos;
    hist_i = (uint8_t)((hist_i + 1) % 10);
    int16_t speed = (int16_t)(pos - old);                  /* 0,1 fok / 10 ms = fok/s */

    /* ---- PWM-frekvencia változás ---- */
    uint16_t f = regs_get16(REG_PWM_FREQ);
    if (f < 50) f = 50;
    if (f > 333) f = 333;
    if (f != pwm_freq_now) { servo_set_freq(f); pwm_freq_now = f; }

    /* ---- védelmek ---- */
    uint8_t torque = regs[REG_TORQUE_ENABLE];
    if (vs_x10 < VS_MIN_X10 || vs_x10 > VS_MAX_X10) control_err_latched |= ERR_VOLTAGE;
    if (control_frame_idle_ms < 0xFFFF) control_frame_idle_ms++;
    if (torque && regs[REG_WATCHDOG] &&
        control_frame_idle_ms > (uint16_t)regs[REG_WATCHDOG] * 10) control_err_latched |= ERR_DRIVER;

    int32_t limit = regs_get16(REG_CURRENT_LIMIT);
    uint8_t warn = 0;
    if (vs_x10 < VS_WARN_X10) warn |= WARN_VOLTAGE;
    if (limit && cur_ma * 5 > limit * 4) warn |= WARN_CURRENT;

    if (torque && limit && cur_ma > limit) {
        if (++overload_ms > (uint16_t)regs[REG_STALL_TIME] * 10) control_err_latched |= ERR_OVERLOAD;
    } else if (overload_ms) {
        overload_ms--;
    }

    if (control_err_latched & ERR_TORQUE_OFF_MASK) {
        torque = 0;
        regs[REG_TORQUE_ENABLE] = 0;
    }

    /* ---- nyomaték be/ki ---- */
    if (torque && !torque_was_on) {
        sp_q16 = pos * 65536;                              /* a mostani állásból indul, nincs ugrás */
        control_goal_changed = 1;
    }
    torque_was_on = torque;

    int32_t goal_raw = (int16_t)regs_get16(REG_GOAL_POS);
    int32_t goal = clamp(goal_raw, (int16_t)regs_get16(REG_MIN_ANGLE), (int16_t)regs_get16(REG_MAX_ANGLE));
    if (goal != goal_raw) warn |= WARN_ANGLE;
    control_warn = warn;

    uint16_t pulse = 0;
    if (!torque) {
        sp_q16 = pos * 65536;
    } else {
        if (control_goal_changed) {
            control_goal_changed = 0;
            uint16_t move_ms   = regs_get16(REG_MOVE_TIME);
            uint16_t max_speed = regs_get16(REG_MAX_SPEED);
            int32_t  dist_q16  = goal * 65536 - sp_q16;
            if (move_ms)        step_q16 = (dist_q16 < 0 ? -dist_q16 : dist_q16) / move_ms;
            else if (max_speed) step_q16 = ((int32_t)(max_speed > 30000 ? 30000 : max_speed) << 16) / 100;
            else                step_q16 = 0;
        }
        int32_t goal_q16 = goal * 65536;
        if (step_q16 == 0) sp_q16 = goal_q16;
        else if (sp_q16 < goal_q16) sp_q16 = (goal_q16 - sp_q16 > step_q16) ? sp_q16 + step_q16 : goal_q16;
        else if (sp_q16 > goal_q16) sp_q16 = (sp_q16 - goal_q16 > step_q16) ? sp_q16 - step_q16 : goal_q16;

        int32_t sp = sp_q16 / 65536;
        if (dir) sp = -sp;
        int32_t p = (int32_t)regs_get16(REG_PULSE_CENTER) + sp * (int32_t)regs_get16(REG_PULSE_SPAN) / 1000;
        pulse = (uint16_t)clamp(p, PULSE_MIN_US, PULSE_MAX_US);
    }
    servo_set_pulse(pulse);                                /* 0 = nincs impulzus */

    /* ---- állapot a regiszterekbe ---- */
    regs_set16(REG_PULSE_OUT, pulse);
    regs_set16(REG_PRESENT_POS, (uint16_t)(int16_t)pos);
    regs_set16(REG_PRESENT_SPEED, (uint16_t)speed);
    regs_set16(REG_PRESENT_CURRENT, (uint16_t)(int16_t)cur_ma);
    regs[REG_VOLTAGE]     = vs_x10;
    regs[REG_TEMPERATURE] = 0;
    regs[REG_ERROR]       = control_err_latched;
    regs[REG_MOVING]      = (torque && ((sp_q16 / 65536) != goal || speed > 5 || speed < -5)) ? 1 : 0;

    chain_tick_1ms();
    led_tick();
}

void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        control_step();
    }
}
