#include "ws2812_app.h"

#if WS2812_APP_LOG_ENABLE
#include "log_uart.h"
#endif

static const ws2812_config_t s_ws2812_config = {
    .gpio_port = WS2812_APP_GPIO_PORT,
    .gpio_rcu  = WS2812_APP_GPIO_RCU,
    .pin       = WS2812_APP_PIN,
    .led_count = WS2812_APP_LED_COUNT,
};

static ws2812_color_t s_frame[WS2812_APP_LED_COUNT];
static uint32_t s_run_elapsed_ms = 0U;
static uint32_t s_run_pos = 0U;

static void ws2812_app_render_running(void)
{
    uint32_t i;
    uint32_t pos;
    uint32_t level;

    for(i = 0U; i < WS2812_APP_LED_COUNT; i++) {
        s_frame[i].r = 0U;
        s_frame[i].g = 0U;
        s_frame[i].b = 0U;
    }

    /* Draw tail LEDs with linearly decreasing brightness */
    for(i = 1U; i <= WS2812_APP_RUN_TAIL_LEN; i++) {
        pos   = (s_run_pos + WS2812_APP_LED_COUNT - i) % WS2812_APP_LED_COUNT;
        level = WS2812_APP_RUN_TAIL_LEN + 1U - i;
        s_frame[pos].r = (uint8_t)((uint32_t)WS2812_APP_RUN_R * level / (WS2812_APP_RUN_TAIL_LEN + 1U));
        s_frame[pos].g = (uint8_t)((uint32_t)WS2812_APP_RUN_G * level / (WS2812_APP_RUN_TAIL_LEN + 1U));
        s_frame[pos].b = (uint8_t)((uint32_t)WS2812_APP_RUN_B * level / (WS2812_APP_RUN_TAIL_LEN + 1U));
    }

    /* Draw head at full brightness */
    s_frame[s_run_pos].r = WS2812_APP_RUN_R;
    s_frame[s_run_pos].g = WS2812_APP_RUN_G;
    s_frame[s_run_pos].b = WS2812_APP_RUN_B;
}

int32_t ws2812_app_init(void)
{
    uint32_t i;
    int32_t  ret;

    ret = ws2812_init(&s_ws2812_config);
    if(ret != 0) {
        return ret;
    }

    for(i = 0U; i < WS2812_APP_LED_COUNT; i++) {
        s_frame[i].r = 0U;
        s_frame[i].g = 0U;
        s_frame[i].b = 0U;
    }

#if WS2812_APP_LOG_ENABLE
    log_uart_write_str("ws2812: init ok, leds=");
    log_uart_write_u32(WS2812_APP_LED_COUNT);
    log_uart_write_str("\r\n");
#endif

    s_run_elapsed_ms = 0U;
    s_run_pos = 0U;

#if WS2812_APP_RUN_ENABLE
    ws2812_app_render_running();
    (void)ws2812_app_show();
#else
    /* Show boot colour */
    (void)ws2812_app_set_all(WS2812_APP_BOOT_R, WS2812_APP_BOOT_G, WS2812_APP_BOOT_B);
#endif

    return 0;
}

void ws2812_app_task(uint32_t elapsed_ms)
{
#if WS2812_APP_RUN_ENABLE
    uint32_t step_ms = WS2812_APP_RUN_STEP_MS;

    if((0U == WS2812_APP_LED_COUNT) || (0U == step_ms)) {
        return;
    }

    s_run_elapsed_ms += elapsed_ms;
    if(s_run_elapsed_ms < step_ms) {
        return;
    }

    while(s_run_elapsed_ms >= step_ms) {
        s_run_elapsed_ms -= step_ms;
        s_run_pos++;
        if(s_run_pos >= WS2812_APP_LED_COUNT) {
            s_run_pos = 0U;
        }
    }

    ws2812_app_render_running();
    (void)ws2812_app_show();
#else
    (void)elapsed_ms;
#endif
}

int32_t ws2812_app_set_all(uint8_t r, uint8_t g, uint8_t b)
{
    uint32_t i;

    for(i = 0U; i < WS2812_APP_LED_COUNT; i++) {
        s_frame[i].r = r;
        s_frame[i].g = g;
        s_frame[i].b = b;
    }
    return ws2812_write(s_frame, WS2812_APP_LED_COUNT);
}

int32_t ws2812_app_set_led(uint32_t idx, uint8_t r, uint8_t g, uint8_t b)
{
    if(idx >= WS2812_APP_LED_COUNT) {
        return -1;
    }
    s_frame[idx].r = r;
    s_frame[idx].g = g;
    s_frame[idx].b = b;
    return 0;
}

int32_t ws2812_app_show(void)
{
    return ws2812_write(s_frame, WS2812_APP_LED_COUNT);
}
