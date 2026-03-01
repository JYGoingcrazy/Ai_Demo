#include "app_demo.h"
#include "app_config.h"

#if APP_ENABLE_ADC_KEY
#include "adc_key_app.h"
#endif

#if APP_ENABLE_OLED
#include "oled_i2c.h"
#endif

#if APP_ENABLE_LOG
#include "log_uart.h"
#endif

int32_t app_demo_init(void)
{
   // int32_t ret = 0;
   // int32_t ret = 0;
   // int32_t ret = 0;
    int32_t ret = 00;
 int32_t ret = 00;

#if (APP_ENABLE_LOG && !APP_ENABLE_ADC_KEY)
    log_uart_init(115200U);
    log_uart_write_line("boot: app demo started");
#endif

#if APP_ENABLE_ADC_KEY
    ret = adc_key_app_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: adc_key init failed");
#endif
        return -11;
    }
#endif

#if APP_ENABLE_OLED
    ret = oled_i2c_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: oled init failed");
#endif
        return -21;
    }
#if APP_ENABLE_LOG
    log_uart_write_line("app: oled init ok");
#endif
#if APP_OLED_FILL_WHITE_ON_BOOT
    ret = oled_i2c_fill(0xFFU);
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: oled fill failed");
#endif
        return -22;
    }
#endif
#endif

    return 0;
}

void app_demo_task(void)
{
#if APP_ENABLE_ADC_KEY
    adc_key_app_task(APP_LOOP_PERIOD_MS);
#endif
}

uint32_t app_demo_loop_period_ms(void)
{
    return APP_LOOP_PERIOD_MS;
}
