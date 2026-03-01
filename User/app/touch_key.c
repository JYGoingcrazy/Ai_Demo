#include "touch_key.h"
#include "gd32f4xx_exti.h"
#include "gd32f4xx_syscfg.h"
#include <stddef.h>

#define TOUCH_KEY_I2C_TIMEOUT 0x20000U

typedef struct {
    touch_key_config_t config;
    uint8_t inited;
    volatile uint8_t irq_pending;
    volatile uint32_t irq_count;
} touch_key_context_t;

static touch_key_context_t s_touch_key;

static uint8_t touch_key_reverse8(uint8_t v)
{
    uint8_t r = 0U;
    uint8_t i;

    for(i = 0U; i < 8U; i++) {
        r <<= 1U;
        r |= (uint8_t)(v & 0x01U);
        v >>= 1U;
    }

    return r;
}

static uint8_t touch_key_reverse4(uint8_t v)
{
    v &= 0x0FU;
    return (uint8_t)(((v & 0x01U) << 3U) |
                     ((v & 0x02U) << 1U) |
                     ((v & 0x04U) >> 1U) |
                     ((v & 0x08U) >> 3U));
}

static int32_t touch_key_config_valid(const touch_key_config_t *config)
{
    if(NULL == config) {
        return -1;
    }

    if((0U == config->i2c_periph) || (0U == config->i2c_rcu)) {
        return -2;
    }

    if((0U == config->i2c_gpio_port) || (0U == config->i2c_gpio_rcu) ||
       (0U == config->i2c_scl_pin) || (0U == config->i2c_sda_pin)) {
        return -3;
    }

    if((0U == config->int_gpio_port) || (0U == config->int_gpio_rcu) ||
       (0U == config->int_pin) || (0U == config->int_exti_line)) {
        return -4;
    }

    if(0U == config->i2c_addr_7bit) {
        return -5;
    }

    return 0;
}

static int32_t touch_key_wait_flag(i2c_flag_enum flag)
{
    uint32_t timeout = TOUCH_KEY_I2C_TIMEOUT;

    while((RESET == i2c_flag_get(s_touch_key.config.i2c_periph, flag)) && (timeout > 0U)) {
        if(SET == i2c_flag_get(s_touch_key.config.i2c_periph, I2C_FLAG_AERR)) {
            i2c_flag_clear(s_touch_key.config.i2c_periph, I2C_FLAG_AERR);
            return -21;
        }
        if(SET == i2c_flag_get(s_touch_key.config.i2c_periph, I2C_FLAG_BERR)) {
            i2c_flag_clear(s_touch_key.config.i2c_periph, I2C_FLAG_BERR);
            return -22;
        }
        if(SET == i2c_flag_get(s_touch_key.config.i2c_periph, I2C_FLAG_LOSTARB)) {
            i2c_flag_clear(s_touch_key.config.i2c_periph, I2C_FLAG_LOSTARB);
            return -23;
        }
        timeout--;
    }

    if(0U == timeout) {
        return -20;
    }

    return 0;
}

static int32_t touch_key_wait_idle(void)
{
    uint32_t timeout = TOUCH_KEY_I2C_TIMEOUT;

    while((SET == i2c_flag_get(s_touch_key.config.i2c_periph, I2C_FLAG_I2CBSY)) && (timeout > 0U)) {
        timeout--;
    }

    if(0U == timeout) {
        return -24;
    }

    return 0;
}

static int32_t touch_key_read_reg(uint8_t reg, uint8_t *value)
{
    uint8_t addr;
    int32_t ret;

    if(NULL == value) {
        return -1;
    }

    ret = touch_key_wait_idle();
    if(ret != 0) {
        return ret;
    }

    addr = (uint8_t)(s_touch_key.config.i2c_addr_7bit << 1U);

    i2c_start_on_bus(s_touch_key.config.i2c_periph);
    ret = touch_key_wait_flag(I2C_FLAG_SBSEND);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }

    i2c_master_addressing(s_touch_key.config.i2c_periph, addr, I2C_TRANSMITTER);
    ret = touch_key_wait_flag(I2C_FLAG_ADDSEND);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }
    i2c_flag_clear(s_touch_key.config.i2c_periph, I2C_FLAG_ADDSEND);

    ret = touch_key_wait_flag(I2C_FLAG_TBE);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }
    i2c_data_transmit(s_touch_key.config.i2c_periph, reg);

    ret = touch_key_wait_flag(I2C_FLAG_BTC);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }

    i2c_start_on_bus(s_touch_key.config.i2c_periph);
    ret = touch_key_wait_flag(I2C_FLAG_SBSEND);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }

    i2c_master_addressing(s_touch_key.config.i2c_periph, addr, I2C_RECEIVER);
    ret = touch_key_wait_flag(I2C_FLAG_ADDSEND);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }
    i2c_ack_config(s_touch_key.config.i2c_periph, I2C_ACK_DISABLE);
    i2c_flag_clear(s_touch_key.config.i2c_periph, I2C_FLAG_ADDSEND);
    i2c_stop_on_bus(s_touch_key.config.i2c_periph);

    ret = touch_key_wait_flag(I2C_FLAG_RBNE);
    if(ret != 0) {
        return ret;
    }

    *value = i2c_data_receive(s_touch_key.config.i2c_periph);
    return 0;
}

int32_t touch_key_init(const touch_key_config_t *config)
{
    int32_t ret;
    uint32_t int_pupd;

    ret = touch_key_config_valid(config);
    if(ret != 0) {
        return ret;
    }

    s_touch_key.config = *config;

    rcu_periph_clock_enable(s_touch_key.config.i2c_gpio_rcu);
    rcu_periph_clock_enable(s_touch_key.config.i2c_rcu);
    rcu_periph_clock_enable(s_touch_key.config.int_gpio_rcu);
    rcu_periph_clock_enable(RCU_SYSCFG);

    gpio_af_set(s_touch_key.config.i2c_gpio_port,
                s_touch_key.config.i2c_gpio_af,
                s_touch_key.config.i2c_scl_pin | s_touch_key.config.i2c_sda_pin);
    gpio_mode_set(s_touch_key.config.i2c_gpio_port,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  s_touch_key.config.i2c_scl_pin | s_touch_key.config.i2c_sda_pin);
    gpio_output_options_set(s_touch_key.config.i2c_gpio_port,
                            GPIO_OTYPE_OD,
                            GPIO_OSPEED_50MHZ,
                            s_touch_key.config.i2c_scl_pin | s_touch_key.config.i2c_sda_pin);

    i2c_deinit(s_touch_key.config.i2c_periph);
    i2c_clock_config(s_touch_key.config.i2c_periph, s_touch_key.config.i2c_speed_hz, I2C_DTCY_2);
    i2c_mode_addr_config(s_touch_key.config.i2c_periph, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, 0x00U);
    i2c_ack_config(s_touch_key.config.i2c_periph, I2C_ACK_DISABLE);
    i2c_enable(s_touch_key.config.i2c_periph);

    int_pupd = (s_touch_key.config.int_active_high != 0U) ? GPIO_PUPD_PULLDOWN : GPIO_PUPD_PULLUP;
    gpio_mode_set(s_touch_key.config.int_gpio_port, GPIO_MODE_INPUT, int_pupd, s_touch_key.config.int_pin);

    syscfg_exti_line_config(s_touch_key.config.int_port_source, s_touch_key.config.int_pin_source);
    exti_init((exti_line_enum)s_touch_key.config.int_exti_line, EXTI_INTERRUPT, EXTI_TRIG_BOTH);
    exti_interrupt_flag_clear((exti_line_enum)s_touch_key.config.int_exti_line);
    nvic_irq_enable(EXTI5_9_IRQn, s_touch_key.config.irq_preempt_prio, s_touch_key.config.irq_sub_prio);

    s_touch_key.irq_pending = 0U;
    s_touch_key.irq_count = 0U;
    s_touch_key.inited = 1U;

    return 0;
}

int32_t touch_key_read_mask(uint16_t *mask, uint8_t *raw0, uint8_t *raw1)
{
    uint8_t out0 = 0U;
    uint8_t out1 = 0U;
    uint8_t low_bits;
    uint8_t high_nibble;
    uint16_t key_mask;
    int32_t ret;

    if((0U == s_touch_key.inited) || (NULL == mask)) {
        return -1;
    }

    ret = touch_key_read_reg(s_touch_key.config.reg_output0, &out0);
    if(ret != 0) {
        return ret;
    }

    ret = touch_key_read_reg(s_touch_key.config.reg_output1, &out1);
    if(ret != 0) {
        return ret;
    }

    low_bits = out0;
    if(s_touch_key.config.out0_bit_reversed != 0U) {
        low_bits = touch_key_reverse8(low_bits);
    }

    if(s_touch_key.config.out1_use_high_nibble != 0U) {
        high_nibble = (uint8_t)((out1 >> 4U) & 0x0FU);
    } else {
        high_nibble = (uint8_t)(out1 & 0x0FU);
    }

    if(s_touch_key.config.out1_bit_reversed != 0U) {
        high_nibble = touch_key_reverse4(high_nibble);
    }

    key_mask = (uint16_t)low_bits | (uint16_t)(((uint16_t)high_nibble) << 8U);
    if(0U == s_touch_key.config.key_active_high) {
        key_mask = (uint16_t)(~key_mask) & 0x0FFFU;
    }

    if(NULL != raw0) {
        *raw0 = out0;
    }
    if(NULL != raw1) {
        *raw1 = out1;
    }
    *mask = key_mask;

    return 0;
}

int32_t touch_key_probe_addr(uint8_t addr_7bit)
{
    uint8_t addr;
    int32_t ret;

    if(0U == s_touch_key.inited) {
        return -1;
    }
    if((addr_7bit == 0U) || (addr_7bit > 0x7FU)) {
        return -2;
    }

    ret = touch_key_wait_idle();
    if(ret != 0) {
        return ret;
    }

    addr = (uint8_t)(addr_7bit << 1U);

    i2c_start_on_bus(s_touch_key.config.i2c_periph);
    ret = touch_key_wait_flag(I2C_FLAG_SBSEND);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }

    i2c_master_addressing(s_touch_key.config.i2c_periph, addr, I2C_TRANSMITTER);
    ret = touch_key_wait_flag(I2C_FLAG_ADDSEND);
    if(ret != 0) {
        i2c_stop_on_bus(s_touch_key.config.i2c_periph);
        return ret;
    }

    i2c_flag_clear(s_touch_key.config.i2c_periph, I2C_FLAG_ADDSEND);
    i2c_stop_on_bus(s_touch_key.config.i2c_periph);
    return 0;
}

void touch_key_set_addr(uint8_t addr_7bit)
{
    if(0U == s_touch_key.inited) {
        return;
    }
    if((addr_7bit == 0U) || (addr_7bit > 0x7FU)) {
        return;
    }
    s_touch_key.config.i2c_addr_7bit = addr_7bit;
}

uint8_t touch_key_get_addr(void)
{
    if(0U == s_touch_key.inited) {
        return 0U;
    }
    return s_touch_key.config.i2c_addr_7bit;
}

void touch_key_set_output_regs(uint8_t reg_output0, uint8_t reg_output1)
{
    if(0U == s_touch_key.inited) {
        return;
    }
    s_touch_key.config.reg_output0 = reg_output0;
    s_touch_key.config.reg_output1 = reg_output1;
}

void touch_key_get_output_regs(uint8_t *reg_output0, uint8_t *reg_output1)
{
    if(0U == s_touch_key.inited) {
        return;
    }
    if(NULL != reg_output0) {
        *reg_output0 = s_touch_key.config.reg_output0;
    }
    if(NULL != reg_output1) {
        *reg_output1 = s_touch_key.config.reg_output1;
    }
}

uint8_t touch_key_get_int_level(void)
{
    if(0U == s_touch_key.inited) {
        return 0U;
    }
    return (uint8_t)gpio_input_bit_get(s_touch_key.config.int_gpio_port, s_touch_key.config.int_pin);
}

uint8_t touch_key_consume_irq(void)
{
    uint8_t pending;

    pending = s_touch_key.irq_pending;
    s_touch_key.irq_pending = 0U;
    return pending;
}

uint32_t touch_key_get_irq_count(void)
{
    return s_touch_key.irq_count;
}

uint8_t touch_key_is_inited(void)
{
    return s_touch_key.inited;
}

void touch_key_irq_handler(void)
{
    if(0U == s_touch_key.inited) {
        return;
    }

    if(SET == exti_interrupt_flag_get((exti_line_enum)s_touch_key.config.int_exti_line)) {
        exti_interrupt_flag_clear((exti_line_enum)s_touch_key.config.int_exti_line);
        s_touch_key.irq_pending = 1U;
        s_touch_key.irq_count++;
    }
}
