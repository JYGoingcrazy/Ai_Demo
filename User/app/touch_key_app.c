#include "touch_key_app.h"

#if TOUCH_KEY_APP_LOG_ENABLE
#include "log_uart.h"
#endif

static const touch_key_config_t s_touch_key_config = {
    .i2c_periph = TOUCH_KEY_APP_I2C_PERIPH,
    .i2c_rcu = TOUCH_KEY_APP_I2C_RCU,
    .i2c_gpio_port = TOUCH_KEY_APP_I2C_GPIO_PORT,
    .i2c_gpio_rcu = TOUCH_KEY_APP_I2C_GPIO_RCU,
    .i2c_scl_pin = TOUCH_KEY_APP_I2C_SCL_PIN,
    .i2c_sda_pin = TOUCH_KEY_APP_I2C_SDA_PIN,
    .i2c_gpio_af = TOUCH_KEY_APP_I2C_GPIO_AF,
    .i2c_speed_hz = TOUCH_KEY_APP_I2C_SPEED,
    .i2c_addr_7bit = TOUCH_KEY_APP_I2C_ADDR_7BIT,
    .reg_output0 = TOUCH_KEY_APP_REG_OUTPUT0,
    .reg_output1 = TOUCH_KEY_APP_REG_OUTPUT1,
    .key_active_high = TOUCH_KEY_APP_KEY_ACTIVE_HIGH,
    .out0_bit_reversed = TOUCH_KEY_APP_OUT0_BIT_REVERSED,
    .out1_use_high_nibble = TOUCH_KEY_APP_OUT1_USE_HIGH_NIBBLE,
    .out1_bit_reversed = TOUCH_KEY_APP_OUT1_BIT_REVERSED,
    .int_gpio_port = TOUCH_KEY_APP_INT_GPIO_PORT,
    .int_gpio_rcu = TOUCH_KEY_APP_INT_GPIO_RCU,
    .int_pin = TOUCH_KEY_APP_INT_PIN,
    .int_port_source = TOUCH_KEY_APP_INT_PORT_SOURCE,
    .int_pin_source = TOUCH_KEY_APP_INT_PIN_SOURCE,
    .int_exti_line = TOUCH_KEY_APP_INT_EXTI_LINE,
    .int_active_high = TOUCH_KEY_APP_INT_ACTIVE_HIGH,
    .irq_preempt_prio = TOUCH_KEY_APP_IRQ_PREEMPT_PRIO,
    .irq_sub_prio = TOUCH_KEY_APP_IRQ_SUB_PRIO
};

volatile touch_key_app_status_t g_touch_key_app_status = {
    .event_down_mask = 0U,
    .event_up_mask = 0U,
    .state_mask = 0U,
    .irq_count = 0U,
    .raw0 = 0U,
    .raw1 = 0U,
    .int_level = 0U,
    .online = 0U
};

static uint16_t s_last_mask = 0U;
static uint32_t s_poll_elapsed_ms = 0U;
static uint8_t s_last_online = 0U;
static uint8_t s_i2c_addr = TOUCH_KEY_APP_I2C_ADDR_7BIT;

#if TOUCH_KEY_APP_LOG_ENABLE
static const char *touch_key_app_label(uint8_t k)
{
    switch(k) {
    case 1U:  return "1";
    case 2U:  return "2";
    case 3U:  return "3";
    case 4U:  return "4";
    case 5U:  return "5";
    case 6U:  return "6";
    case 7U:  return "7";
    case 8U:  return "8";
    case 9U:  return "9";
    case 10U: return "*";
    case 11U: return "0";
    case 12U: return "#";
    default:  return "?";
    }
}

static void touch_key_app_log_key_events(const char *tag, uint16_t mask)
{
    uint8_t k;

    for(k = 0U; k < 12U; k++) {
        if((mask & (uint16_t)(1U << k)) != 0U) {
            log_uart_write_str(tag);
            log_uart_write_str(" key=");
            log_uart_write_str(touch_key_app_label((uint8_t)(k + 1U)));
            log_uart_write_str(" (k");
            log_uart_write_u32((uint32_t)(k + 1U));
            log_uart_write_str(")");
            log_uart_write_str("\r\n");
        }
    }
}

static void touch_key_app_log_online(uint8_t online)
{
    if(online != 0U) {
        log_uart_write_line("touch: online");
    } else {
        log_uart_write_line("touch: offline");
    }
}
#endif

int32_t touch_key_app_init(void)
{
    const uint8_t addr_candidates[] = {TOUCH_KEY_APP_I2C_ADDR_7BIT, 0x40U, 0x42U, 0x44U};
    touch_key_config_t cfg;
    int32_t ret;
    uint16_t tmp_mask = 0U;
    uint8_t tmp_raw0 = 0U;
    uint8_t tmp_raw1 = 0U;
    uint8_t i;
    uint8_t j;
    uint8_t duplicate;
    uint8_t detected = 0U;

    cfg = s_touch_key_config;

    for(i = 0U; i < (uint8_t)(sizeof(addr_candidates) / sizeof(addr_candidates[0])); i++) {
        duplicate = 0U;
        for(j = 0U; j < i; j++) {
            if(addr_candidates[i] == addr_candidates[j]) {
                duplicate = 1U;
                break;
            }
        }
        if(duplicate != 0U) {
            continue;
        }

        cfg.i2c_addr_7bit = addr_candidates[i];
        ret = touch_key_init(&cfg);
        if(ret != 0) {
            continue;
        }

        ret = touch_key_read_mask(&tmp_mask, &tmp_raw0, &tmp_raw1);
        if(ret == 0) {
            s_i2c_addr = cfg.i2c_addr_7bit;
            detected = 1U;
            break;
        }
    }

    if(0U == detected) {
        return -31;
    }

    s_last_mask = 0U;
    s_poll_elapsed_ms = 0U;
    s_last_online = 0U;

    g_touch_key_app_status.event_down_mask = 0U;
    g_touch_key_app_status.event_up_mask = 0U;
    g_touch_key_app_status.state_mask = 0U;
    g_touch_key_app_status.irq_count = 0U;
    g_touch_key_app_status.raw0 = tmp_raw0;
    g_touch_key_app_status.raw1 = tmp_raw1;
    g_touch_key_app_status.i2c_addr = s_i2c_addr;
    g_touch_key_app_status.int_level = touch_key_get_int_level();
    g_touch_key_app_status.online = 1U;

#if TOUCH_KEY_APP_LOG_ENABLE
    log_uart_write_line("touch: init ok");
    log_uart_write_str("touch: addr=");
    log_uart_write_u32((uint32_t)s_i2c_addr);
    log_uart_write_str(" out0=");
    log_uart_write_u32((uint32_t)TOUCH_KEY_APP_REG_OUTPUT0);
    log_uart_write_str(" out1=");
    log_uart_write_u32((uint32_t)TOUCH_KEY_APP_REG_OUTPUT1);
    log_uart_write_str(" map=");
    log_uart_write_u32((uint32_t)TOUCH_KEY_APP_OUT0_BIT_REVERSED);
    log_uart_write_str("/");
    log_uart_write_u32((uint32_t)TOUCH_KEY_APP_OUT1_USE_HIGH_NIBBLE);
    log_uart_write_str("/");
    log_uart_write_u32((uint32_t)TOUCH_KEY_APP_OUT1_BIT_REVERSED);
    log_uart_write_str("\r\n");
#endif

    return 0;
}

void touch_key_app_task(uint32_t elapsed_ms)
{
    uint8_t need_poll = 0U;
    uint8_t raw0 = 0U;
    uint8_t raw1 = 0U;
    uint16_t mask = 0U;
    uint16_t changed;
    int32_t ret;

    if(0U == touch_key_is_inited()) {
        return;
    }

    g_touch_key_app_status.event_down_mask = 0U;
    g_touch_key_app_status.event_up_mask = 0U;
    g_touch_key_app_status.int_level = touch_key_get_int_level();
    g_touch_key_app_status.irq_count = touch_key_get_irq_count();
    g_touch_key_app_status.i2c_addr = s_i2c_addr;

    if(touch_key_consume_irq() != 0U) {
        need_poll = 1U;
    }

    s_poll_elapsed_ms += elapsed_ms;
    if(s_poll_elapsed_ms >= TOUCH_KEY_APP_POLL_PERIOD_MS) {
        s_poll_elapsed_ms = 0U;
        need_poll = 1U;
    }

    if(0U == need_poll) {
        return;
    }

    ret = touch_key_read_mask(&mask, &raw0, &raw1);
    if(ret != 0) {
        g_touch_key_app_status.online = 0U;
        if(s_last_online != 0U) {
            s_last_online = 0U;
#if TOUCH_KEY_APP_LOG_ENABLE
            touch_key_app_log_online(0U);
#endif
        }
        return;
    }

    g_touch_key_app_status.online = 1U;
    g_touch_key_app_status.raw0 = raw0;
    g_touch_key_app_status.raw1 = raw1;
    g_touch_key_app_status.state_mask = mask;

    changed = (uint16_t)(mask ^ s_last_mask);
    g_touch_key_app_status.event_down_mask = (uint16_t)(changed & mask);
    g_touch_key_app_status.event_up_mask = (uint16_t)(changed & s_last_mask);
    s_last_mask = mask;

    if(0U == s_last_online) {
        s_last_online = 1U;
#if TOUCH_KEY_APP_LOG_ENABLE
        touch_key_app_log_online(1U);
#endif
    }

#if TOUCH_KEY_APP_LOG_ENABLE
    if(g_touch_key_app_status.event_down_mask != 0U) {
        touch_key_app_log_key_events("touch:down", g_touch_key_app_status.event_down_mask);
    }
    if(g_touch_key_app_status.event_up_mask != 0U) {
        touch_key_app_log_key_events("touch:up", g_touch_key_app_status.event_up_mask);
    }
#endif
}

const touch_key_app_status_t *touch_key_app_get_status(void)
{
    return (const touch_key_app_status_t *)&g_touch_key_app_status;
}

void touch_key_app_irq_handler(void)
{
    touch_key_irq_handler();
}
