#ifndef HW_H
#define HW_H

#include <stdint.h>
#include "config.h"

/* ADC-csatornák sorrendje a DMA-pufferben */
#define ADC_IDX_POT    0    /* PC4, ADC2 */
#define ADC_IDX_VS     1    /* PD2, ADC3 */
#define ADC_IDX_CUR    2    /* PD4, ADC7 = belső műveleti erősítő kimenete */

extern volatile uint16_t adc_buf[ADC_CH_COUNT * ADC_OVERSAMPLE];

void     hw_init(void);
void     hw_uart_init(uint32_t baud);
void     servo_set_freq(uint16_t hz);    /* 50..333 Hz */
void     servo_set_pulse(uint16_t us);   /* 0 = nincs impulzus */
void     led_rgb(uint8_t r, uint16_t g, uint8_t b);  /* g: 0..999 PWM */
uint32_t adc_sum(uint8_t idx);           /* ADC_OVERSAMPLE minta összege */

#endif
