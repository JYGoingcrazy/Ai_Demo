#include "ws2812.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stddef.h>

/*
 * Timing via DWT cycle counter (Cortex-M3/M4/M7).
 * Independent of Flash wait states and ART cache state.
 *
 * WS2812B spec:
 *   T0H = 350 ns    T0L = 900 ns
 *   T1H = 900 ns    T1L = 350 ns
 *   Reset > 50 µs
 */

/* DWT registers (Cortex-M4, fixed addresses) */
#define WS2812_DWT_DEMCR     (*(volatile uint32_t *)0xE000EDFC)
#define WS2812_DWT_CYCCNT    (*(volatile uint32_t *)0xE0001004)
#define WS2812_DWT_CTRL      (*(volatile uint32_t *)0xE0001000)
#define WS2812_DEMCR_TRCENA  (1UL << 24)
#define WS2812_CYCCNTENA     (1UL << 0)

/* Convert nanoseconds to CPU cycles at compile time */
#define WS2812_NS_TO_CYC(ns) \
    ((uint32_t)((uint64_t)(ns) * WS2812_CPU_HZ / 1000000000UL))

#define WS2812_T0H_CYC  WS2812_NS_TO_CYC(350U)    /* bit '0' high  */
#define WS2812_T0L_CYC  WS2812_NS_TO_CYC(900U)    /* bit '0' low   */
#define WS2812_T1H_CYC  WS2812_NS_TO_CYC(900U)    /* bit '1' high  */
#define WS2812_T1L_CYC  WS2812_NS_TO_CYC(350U)    /* bit '1' low   */
#define WS2812_RST_CYC  WS2812_NS_TO_CYC(55000U)  /* reset pulse   */

typedef struct {
    ws2812_config_t config;
    uint8_t         inited;
} ws2812_ctx_t;

static ws2812_ctx_t s_ws2812;

/* ---------- DWT helpers --------------------------------------------------- */

static void ws2812_dwt_init(void)
{
    WS2812_DWT_DEMCR |= WS2812_DEMCR_TRCENA;
    WS2812_DWT_CYCCNT = 0U;
    WS2812_DWT_CTRL  |= WS2812_CYCCNTENA;
}

/* ---------- internal bit-bang (called inside critical section) ------------ */

/*
 * Send one byte MSB-first.  WS2812 colour order: G → R → B.
 * Timing uses DWT->CYCCNT so it is unaffected by Flash wait states.
 */
static void ws2812_send_byte(uint8_t byte)
{
    uint8_t  i;
    uint32_t port = s_ws2812.config.gpio_port;
    uint32_t pin  = s_ws2812.config.pin;
    uint32_t t;

    for(i = 0U; i < 8U; i++) {
        if(byte & 0x80U) {
            /* Bit '1': long high, short low */
            t = WS2812_DWT_CYCCNT;
            GPIO_BOP(port) = pin;
            while((WS2812_DWT_CYCCNT - t) < WS2812_T1H_CYC) {}
            GPIO_BC(port) = pin;
            t = WS2812_DWT_CYCCNT;
            while((WS2812_DWT_CYCCNT - t) < WS2812_T1L_CYC) {}
        } else {
            /* Bit '0': short high, long low */
            t = WS2812_DWT_CYCCNT;
            GPIO_BOP(port) = pin;
            while((WS2812_DWT_CYCCNT - t) < WS2812_T0H_CYC) {}
            GPIO_BC(port) = pin;
            t = WS2812_DWT_CYCCNT;
            while((WS2812_DWT_CYCCNT - t) < WS2812_T0L_CYC) {}
        }
        byte <<= 1U;
    }
}

/* ---------- public API ----------------------------------------------------- */

int32_t ws2812_init(const ws2812_config_t *config)
{
    if(NULL == config) {
        return -1;
    }
    if((0U == config->gpio_port) || (0U == config->gpio_rcu) || (0U == config->pin)) {
        return -2;
    }
    if(0U == config->led_count) {
        return -3;
    }

    ws2812_dwt_init();

    s_ws2812.config = *config;

    rcu_periph_clock_enable(s_ws2812.config.gpio_rcu);
    gpio_mode_set(s_ws2812.config.gpio_port,
                  GPIO_MODE_OUTPUT, GPIO_PUPD_NONE,
                  s_ws2812.config.pin);
    gpio_output_options_set(s_ws2812.config.gpio_port,
                            GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ,
                            s_ws2812.config.pin);
    /* Idle state: HIGH */
    GPIO_BOP(s_ws2812.config.gpio_port) = s_ws2812.config.pin;

    s_ws2812.inited = 1U;
    ws2812_clear();

    return 0;
}

int32_t ws2812_write(const ws2812_color_t *colors, uint32_t count)
{
    uint32_t i;
    uint32_t t;

    if(0U == s_ws2812.inited) {
        return -1;
    }
    if(NULL == colors || 0U == count) {
        return -2;
    }
    if(count > s_ws2812.config.led_count) {
        count = s_ws2812.config.led_count;
    }

    taskENTER_CRITICAL();

    /* Reset pulse: hold DIN low > 50 µs so WS2812 is ready to receive */
    t = WS2812_DWT_CYCCNT;
    GPIO_BC(s_ws2812.config.gpio_port) = s_ws2812.config.pin;
    while((WS2812_DWT_CYCCNT - t) < WS2812_RST_CYC) {}

    /* Send colour data; WS2812 expects GRB byte order */
    for(i = 0U; i < count; i++) {
        ws2812_send_byte(colors[i].g);
        ws2812_send_byte(colors[i].r);
        ws2812_send_byte(colors[i].b);
    }

    /* Final reset: latch the new colour data into the LEDs */
    t = WS2812_DWT_CYCCNT;
    GPIO_BC(s_ws2812.config.gpio_port) = s_ws2812.config.pin;
    while((WS2812_DWT_CYCCNT - t) < WS2812_RST_CYC) {}
    GPIO_BOP(s_ws2812.config.gpio_port) = s_ws2812.config.pin;

    taskEXIT_CRITICAL();

    return 0;
}

void ws2812_clear(void)
{
    uint32_t i;
    uint32_t t;

    if(0U == s_ws2812.inited) {
        return;
    }

    taskENTER_CRITICAL();

    /* Reset pulse */
    t = WS2812_DWT_CYCCNT;
    GPIO_BC(s_ws2812.config.gpio_port) = s_ws2812.config.pin;
    while((WS2812_DWT_CYCCNT - t) < WS2812_RST_CYC) {}

    /* led_count × 24 zero bits → colour (0, 0, 0) = off */
    for(i = 0U; i < s_ws2812.config.led_count; i++) {
        ws2812_send_byte(0U);
        ws2812_send_byte(0U);
        ws2812_send_byte(0U);
    }

    /* Final reset */
    t = WS2812_DWT_CYCCNT;
    GPIO_BC(s_ws2812.config.gpio_port) = s_ws2812.config.pin;
    while((WS2812_DWT_CYCCNT - t) < WS2812_RST_CYC) {}
    GPIO_BOP(s_ws2812.config.gpio_port) = s_ws2812.config.pin;

    taskEXIT_CRITICAL();
}

uint8_t ws2812_is_inited(void)
{
    return s_ws2812.inited;
}
