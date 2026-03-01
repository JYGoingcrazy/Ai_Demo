#include "xl7219_app.h"

#if XL7219_APP_LOG_ENABLE
#include "log_uart.h"
#endif

static const xl7219_config_t s_xl7219_config = {
    .spi_periph = XL7219_APP_SPI_PERIPH,
    .spi_rcu = XL7219_APP_SPI_RCU,
    .gpio_port = XL7219_APP_GPIO_PORT,
    .gpio_rcu = XL7219_APP_GPIO_RCU,
    .pin_sck = XL7219_APP_PIN_CLK,
    .pin_mosi = XL7219_APP_PIN_DIN,
    .pin_cs = XL7219_APP_PIN_CS,
    .gpio_af = XL7219_APP_GPIO_AF,
    .spi_prescaler = XL7219_APP_SPI_PRESCALER
};

volatile xl7219_app_status_t g_xl7219_app_status = {
    .inited = 0U,
    .brightness = XL7219_APP_BRIGHTNESS,
    .frame = {0}
};

static const uint8_t s_boot_frame[8] = {
    0x3CU,
    0x42U,
    0xA5U,
    0x81U,
    0xA5U,
    0x99U,
    0x42U,
    0x3CU
};

int32_t xl7219_app_init(void)
{
    uint8_t i;
    int32_t ret;

    ret = xl7219_init(&s_xl7219_config);
    if(ret != 0) {
        return ret;
    }

    ret = xl7219_set_intensity((uint8_t)(XL7219_APP_BRIGHTNESS & 0x0FU));
    if(ret != 0) {
        return ret;
    }

#if XL7219_APP_BOOT_DISPLAY_TEST
    ret = xl7219_set_display_test(1U);
    if(ret != 0) {
        return ret;
    }
#else
    ret = xl7219_write_frame(s_boot_frame);
    if(ret != 0) {
        return ret;
    }
#endif

    g_xl7219_app_status.inited = 1U;
    g_xl7219_app_status.brightness = (uint8_t)(XL7219_APP_BRIGHTNESS & 0x0FU);
    for(i = 0U; i < 8U; i++) {
#if XL7219_APP_BOOT_DISPLAY_TEST
        g_xl7219_app_status.frame[i] = 0xFFU;
#else
        g_xl7219_app_status.frame[i] = s_boot_frame[i];
#endif
    }

#if XL7219_APP_LOG_ENABLE
    log_uart_write_line("xl7219: init ok");
    log_uart_write_str("xl7219: spi0 pa5/pa7 cs=pa6 bright=");
    log_uart_write_u32((uint32_t)g_xl7219_app_status.brightness);
    log_uart_write_str("\r\n");
#if XL7219_APP_BOOT_DISPLAY_TEST
    log_uart_write_line("xl7219: display-test=ON");
#endif
#endif

    return 0;
}

void xl7219_app_task(uint32_t elapsed_ms)
{
    (void)elapsed_ms;
}

const xl7219_app_status_t *xl7219_app_get_status(void)
{
    return (const xl7219_app_status_t *)&g_xl7219_app_status;
}
