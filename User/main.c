#include "gd32f4xx.h"
#include "gd32f4xx_misc.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app/app_config.h"
#include "app/log_uart.h"
#include "app/app_demo.h"
#include "app/ws2812_app.h"
#if APP_ENABLE_SEG188
#include "app/seg188_app.h"
#endif

static volatile uint32_t g_rtos_heartbeat_counter = 0U;
static volatile uint8_t g_rtos_app_ready = 0U;

static void app_demo_rtos_task(void *pvParameters)
{
    int32_t init_ret;
    TickType_t xLastWakeTime;
    TickType_t xPeriodTicks;

    (void)pvParameters;

#if APP_ENABLE_LOG
    log_uart_init(115200U);
    log_uart_write_line("rtos: app init start");
#endif

    init_ret = app_demo_init();
    if(init_ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_str("rtos: app init failed, code=");
        if(init_ret < 0) {
            log_uart_write_char('-');
            log_uart_write_u32((uint32_t)(-init_ret));
        } else {
            log_uart_write_u32((uint32_t)init_ret);
        }
        log_uart_write_str("\r\n");
#endif
        vTaskSuspend(NULL);
    }

    g_rtos_app_ready = 1U;
#if APP_ENABLE_LOG
    log_uart_write_line("rtos: app init ok");
#endif

    xPeriodTicks = pdMS_TO_TICKS(app_demo_loop_period_ms());
    if(xPeriodTicks == 0U) {
        xPeriodTicks = 1U;
    }
    xLastWakeTime = xTaskGetTickCount();

    while(1) {
        app_demo_task();
        vTaskDelayUntil(&xLastWakeTime, xPeriodTicks);
    }
}

static void rtos_heartbeat_task(void *pvParameters)
{
    (void)pvParameters;

    while(1) {
        g_rtos_heartbeat_counter++;
#if APP_ENABLE_LOG
#if APP_LOG_HEARTBEAT_ENABLE
        if(g_rtos_app_ready != 0U) {
            log_uart_write_str("rtos hb count=");
            log_uart_write_u32(g_rtos_heartbeat_counter);
            log_uart_write_str(" tick=");
            log_uart_write_u32((uint32_t)xTaskGetTickCount());
            log_uart_write_str("\r\n");
        }
#endif
#endif
        vTaskDelay(pdMS_TO_TICKS(1000U));
    }
}

void vApplicationTickHook(void)
{
#if APP_ENABLE_SEG188
    seg188_app_scan_tick();
#endif
}

/* Send WS2812 "all off" before FreeRTOS starts (uses ws2812_app pin config). */
#define WS2812_ONBOARD_COUNT 8U   /* send to >= actual LED count to cover all */

static void ws2812_all_off(void)
{
    uint32_t led, bit;
    volatile uint32_t d;

    rcu_periph_clock_enable(WS2812_APP_GPIO_RCU);

    gpio_mode_set(WS2812_APP_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, WS2812_APP_PIN);
    gpio_output_options_set(WS2812_APP_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, WS2812_APP_PIN);

    /* Reset: hold DIN low > 50 us so WS2812 is ready to receive */
    GPIO_BC(WS2812_APP_GPIO_PORT) = WS2812_APP_PIN;
    for(d = 0U; d < 1500U; d++) { __NOP(); }

    /* WS2812_ONBOARD_COUNT x 24 zero bits -> colour (0, 0, 0) = off */
    for(led = 0U; led < WS2812_ONBOARD_COUNT; led++) {
        for(bit = 0U; bit < 24U; bit++) {
            /* T0H ~= 400 ns: high for ~8 iters x 6 cycles + GPIO ~= 340 ns */
            GPIO_BOP(WS2812_APP_GPIO_PORT) = WS2812_APP_PIN;
            for(d = 0U; d < 8U; d++) { __NOP(); }
            /* T0L ~= 850 ns: low for ~19 iters x 6 cycles + GPIO ~= 730 ns */
            GPIO_BC(WS2812_APP_GPIO_PORT) = WS2812_APP_PIN;
            for(d = 0U; d < 19U; d++) { __NOP(); }
        }
    }

    /* Final reset: latch the all-zero data -> LEDs turn off */
    for(d = 0U; d < 1500U; d++) { __NOP(); }

    GPIO_BOP(WS2812_APP_GPIO_PORT) = WS2812_APP_PIN;
}

int main(void)
{
    BaseType_t task_ret;

    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);

#if APP_WS2812_DATA_HOLD_LOW
    ws2812_all_off();
#endif

#if APP_ENABLE_LOG
    log_uart_init(115200U);
    log_uart_write_line("boot: main start");
#endif

    task_ret = xTaskCreate(app_demo_rtos_task,
                           "app",
                           configMINIMAL_STACK_SIZE * 2U,
                           NULL,
                           (UBaseType_t)(tskIDLE_PRIORITY + 2U),
                           NULL);
    if(pdPASS != task_ret) {
#if APP_ENABLE_LOG
        log_uart_write_line("boot: create app task failed");
#endif
        while(1) {
        }
    }

    task_ret = xTaskCreate(rtos_heartbeat_task,
                           "hb",
                           configMINIMAL_STACK_SIZE,
                           NULL,
                           (UBaseType_t)(tskIDLE_PRIORITY + 1U),
                           NULL);
    if(pdPASS != task_ret) {
#if APP_ENABLE_LOG
        log_uart_write_line("boot: create hb task failed");
#endif
        while(1) {
        }
    }

#if APP_ENABLE_LOG
    log_uart_write_line("boot: start scheduler");
#endif
    vTaskStartScheduler();

#if APP_ENABLE_LOG
    log_uart_write_line("boot: scheduler returned");
#endif
    while(1) {
        /* Should never get here unless heap/port setup fails. */
    }
}
