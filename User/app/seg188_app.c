#include "seg188_app.h"
#include "FreeRTOSConfig.h"

#if SEG188_APP_LOG_ENABLE
#include "log_uart.h"
#endif

#define SEG188_APP_DISPLAY_NUM 100U

static const uint8_t s_digit_table[10] = {
    0x3FU, /* 0 */
    0x06U, /* 1 */
    0x5BU, /* 2 */
    0x4FU, /* 3 */
    0x66U, /* 4 */
    0x6DU, /* 5 */
    0x7DU, /* 6 */
    0x07U, /* 7 */
    0x7FU, /* 8 */
    0x6FU  /* 9 */
};

static const seg188_config_t s_seg188_config = {
    .gpio_port = SEG188_APP_GPIO_PORT,
    .gpio_rcu = SEG188_APP_GPIO_RCU,
    .pin_led1 = SEG188_APP_PIN_LED1,
    .pin_led2 = SEG188_APP_PIN_LED2,
    .pin_led3 = SEG188_APP_PIN_LED3,
    .pin_led4 = SEG188_APP_PIN_LED4,
    .pin_led5 = SEG188_APP_PIN_LED5,
    .active_low = SEG188_APP_ACTIVE_LOW
};

volatile seg188_app_status_t g_seg188_app_status = {
    .mask = 0U,
    .mode = 1U,
    .intensity = 0U,
    .state = SEG188_APP_STATE_OFF
};

static uint8_t seg188_app_clamp_mode(uint8_t mode)
{
    if((mode < 1U) || (mode > 3U)) {
        return 1U;
    }
    return mode;
}

static uint8_t seg188_app_clamp_intensity(uint8_t intensity)
{
    if(intensity > 2U) {
        return 2U;
    }
    return intensity;
}

static uint32_t seg188_app_digit_to_state_digit3(uint8_t digit)
{
    uint32_t state = 0U;
    uint8_t seg;

    if(digit > 9U) {
        return 0U;
    }

    seg = s_digit_table[digit];
    if((seg & 0x01U) != 0U) { state |= SEG188_BIT_A3; }
    if((seg & 0x02U) != 0U) { state |= SEG188_BIT_B3; }
    if((seg & 0x04U) != 0U) { state |= SEG188_BIT_C3; }
    if((seg & 0x08U) != 0U) { state |= SEG188_BIT_D3; }
    if((seg & 0x10U) != 0U) { state |= SEG188_BIT_E3; }
    if((seg & 0x20U) != 0U) { state |= SEG188_BIT_F3; }
    if((seg & 0x40U) != 0U) { state |= SEG188_BIT_G3; }

    return state;
}

static uint32_t seg188_app_digit_to_state_digit2(uint8_t digit)
{
    uint32_t state = 0U;
    uint8_t seg;

    if(digit > 9U) {
        return 0U;
    }

    seg = s_digit_table[digit];
    if((seg & 0x01U) != 0U) { state |= SEG188_BIT_A2; }
    if((seg & 0x02U) != 0U) { state |= SEG188_BIT_B2; }
    if((seg & 0x04U) != 0U) { state |= SEG188_BIT_C2; }
    if((seg & 0x08U) != 0U) { state |= SEG188_BIT_D2; }
    if((seg & 0x10U) != 0U) { state |= SEG188_BIT_E2; }
    if((seg & 0x20U) != 0U) { state |= SEG188_BIT_F2; }
    if((seg & 0x40U) != 0U) { state |= SEG188_BIT_G2; }

    return state;
}

static uint32_t seg188_app_num_to_state(uint8_t num)
{
    uint32_t state = 0U;
    uint8_t shi;
    uint8_t ge;

    if(num > 100U) {
        num = 100U;
    }

    if(num == 100U) {
        state |= SEG188_BIT_B1 | SEG188_BIT_C1;
        state |= seg188_app_digit_to_state_digit2(0U);
        state |= seg188_app_digit_to_state_digit3(0U);
    } else {
        shi = (uint8_t)(num / 10U);
        ge = (uint8_t)(num % 10U);

        if(shi != 0U) {
            state |= seg188_app_digit_to_state_digit2(shi);
        }
        state |= seg188_app_digit_to_state_digit3(ge);
    }

#if SEG188_APP_ICON_L1_ON
    state |= SEG188_BIT_L1;
#endif
#if SEG188_APP_ICON_L2_ON
    state |= SEG188_BIT_L2;
#endif

    return state;
}

static void seg188_app_show_num(uint8_t num)
{
    uint32_t state = seg188_app_num_to_state(num);
    seg188_set_state(state);
}

int32_t seg188_app_init(void)
{
    int32_t ret;

    ret = seg188_init(&s_seg188_config);
    if(ret != 0) {
        return ret;
    }

    seg188_app_show_num((uint8_t)SEG188_APP_DISPLAY_NUM);

    g_seg188_app_status.mask = (uint8_t)(seg188_get_state() & 0x1FU);
    g_seg188_app_status.mode = 1U;
    g_seg188_app_status.intensity = 0U;
    g_seg188_app_status.state = SEG188_APP_STATE_OFF;

#if SEG188_APP_LOG_ENABLE
    log_uart_write_line("seg188: init ok");
    log_uart_write_str("seg188: num=");
    log_uart_write_u32((uint32_t)SEG188_APP_DISPLAY_NUM);
    log_uart_write_str(" state=");
    log_uart_write_u32(seg188_get_state());
    log_uart_write_str("\r\n");
#endif

    return 0;
}

void seg188_app_set_mask(uint8_t mask)
{
    mask &= 0x1FU;
    seg188_write_mask(mask);
    g_seg188_app_status.mask = mask;
}

void seg188_app_update(uint32_t elapsed_ms, uint8_t mode, uint8_t intensity, uint8_t state)
{
    (void)elapsed_ms;
    (void)mode;
    (void)intensity;
    (void)state;

#if (configUSE_TICK_HOOK == 0)
    seg188_scan_step();
#endif

    g_seg188_app_status.mode = seg188_app_clamp_mode(mode);
    g_seg188_app_status.intensity = seg188_app_clamp_intensity(intensity);
    g_seg188_app_status.state = state;
    g_seg188_app_status.mask = (uint8_t)(seg188_get_state() & 0x1FU);
}

void seg188_app_scan_tick(void)
{
    seg188_scan_step();
}

const seg188_app_status_t *seg188_app_get_status(void)
{
    return (const seg188_app_status_t *)&g_seg188_app_status;
}

void seg188_app_release(void)
{
    seg188_release();
}

