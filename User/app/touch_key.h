#ifndef TOUCH_KEY_H
#define TOUCH_KEY_H

#include "gd32f4xx.h"
#include <stdint.h>

typedef struct {
    uint32_t i2c_periph;
    uint32_t i2c_rcu;
    uint32_t i2c_gpio_port;
    uint32_t i2c_gpio_rcu;
    uint32_t i2c_scl_pin;
    uint32_t i2c_sda_pin;
    uint8_t i2c_gpio_af;
    uint32_t i2c_speed_hz;
    uint8_t i2c_addr_7bit;
    uint8_t reg_output0;
    uint8_t reg_output1;
    uint8_t key_active_high;
    uint8_t out0_bit_reversed;
    uint8_t out1_use_high_nibble;
    uint8_t out1_bit_reversed;
    uint32_t int_gpio_port;
    uint32_t int_gpio_rcu;
    uint32_t int_pin;
    uint8_t int_port_source;
    uint8_t int_pin_source;
    uint32_t int_exti_line;
    uint8_t int_active_high;
    uint8_t irq_preempt_prio;
    uint8_t irq_sub_prio;
} touch_key_config_t;

int32_t touch_key_init(const touch_key_config_t *config);
int32_t touch_key_read_mask(uint16_t *mask, uint8_t *raw0, uint8_t *raw1);
int32_t touch_key_probe_addr(uint8_t addr_7bit);
void touch_key_set_addr(uint8_t addr_7bit);
uint8_t touch_key_get_addr(void);
void touch_key_set_output_regs(uint8_t reg_output0, uint8_t reg_output1);
void touch_key_get_output_regs(uint8_t *reg_output0, uint8_t *reg_output1);
uint8_t touch_key_get_int_level(void);
uint8_t touch_key_consume_irq(void);
uint32_t touch_key_get_irq_count(void);
uint8_t touch_key_is_inited(void);
void touch_key_irq_handler(void);

#endif /* TOUCH_KEY_H */
