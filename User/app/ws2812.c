#include "ws2812.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stddef.h>

/*
 * Bit-bang timing calibrated for GD32F407 at 168 MHz
 * (ART cache warm, ~6 cycles per empty loop iteration).
 *
 * WS2812 spec (B variant):
 *   T0H = 400 ns ± 150 ns   T0L = 850 ns ± 150 ns
 *   T1H = 800 ns ± 150 ns   T1L = 450 ns ± 150 ns
 *   Reset > 50 µs
 *
 * Measured (approx):
 *   8  iters × 6 cyc + GPIO overhead ≈ 340 ns  (T0H)
 *   19 iters × 6 cyc + GPIO overhead ≈ 730 ns  (T0L)
 *   22 iters × 6 cyc + GPIO overhead ≈ 786 ns  (T1H)
 *   12 iters × 6 cyc + GPIO overhead ≈ 429 ns  (T1L)
 *   1500 iters                        ≈  54 µs  (Reset)
 */
#define WS2812_T0H   8U
#define WS2812_T0L  19U
#define WS2812_T1H  22U
#define WS2812_T1L  12U
#define WS2812_RST  1500U

typedef struct {
    ws2812_config_t config;
    uint8_t         inited;
} ws2812_ctx_t;

static ws2812_ctx_t s_ws2812;

/* ---------- internal bit-bang helpers (called inside critical section) ---- */

/*
 * Send one byte MSB-first.  WS2812 colour order: G → R → B.
 * The volatile loop variable prevents the compiler from discarding NOPs.
 */
static void ws2812_send_byte(uint8_t byte)
{
    volatile uint32_t d;
    uint8_t           i;
    uint32_t          port = s_ws2812.config.gpio_port;
    uint32_t          pin  = s_ws2812.config.pin;

    for(i = 0U; i < 8U; i++) {
        if(byte & 0x80U) {
            /* Bit '1': long high, short low */
            GPIO_BOP(port) = pin;
            for(d = 0U; d < WS2812_T1H; d++) { __NOP(); }
            GPIO_BC(port)  = pin;
            for(d = 0U; d < WS2812_T1L; d++) { __NOP(); }
        } else {
            /* Bit '0': short high, long low */
            GPIO_BOP(port) = pin;
            for(d = 0U; d < WS2812_T0H; d++) { __NOP(); }
            GPIO_BC(port)  = pin;
            for(d = 0U; d < WS2812_T0L; d++) { __NOP(); }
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
    volatile uint32_t d;
    uint32_t          i;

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

    /* Reset pulse: hold DIN low > 50 µs so LEDs are ready to receive */
    GPIO_BC(s_ws2812.config.gpio_port) = s_ws2812.config.pin;
    for(d = 0U; d < WS2812_RST; d++) { __NOP(); }

    /* Send colour data; WS2812 expects GRB byte order */
    for(i = 0U; i < count; i++) {
        ws2812_send_byte(colors[i].g);
        ws2812_send_byte(colors[i].r);
        ws2812_send_byte(colors[i].b);
    }

    /* Final reset: latch the new colour data into the LEDs */
    GPIO_BC(s_ws2812.config.gpio_port) = s_ws2812.config.pin;
    for(d = 0U; d < WS2812_RST; d++) { __NOP(); }
    GPIO_BOP(s_ws2812.config.gpio_port) = s_ws2812.config.pin;

    taskEXIT_CRITICAL();

    return 0;
}

void ws2812_clear(void)
{
    volatile uint32_t d;
    uint32_t          i, bit;
    uint32_t          port = s_ws2812.config.gpio_port;
    uint32_t          pin  = s_ws2812.config.pin;

    if(0U == s_ws2812.inited) {
        return;
    }

    taskENTER_CRITICAL();

    /* Reset pulse */
    GPIO_BC(port) = pin;
    for(d = 0U; d < WS2812_RST; d++) { __NOP(); }

    /* led_count × 24 zero bits → colour (0, 0, 0) = off */
    for(i = 0U; i < s_ws2812.config.led_count; i++) {
        for(bit = 0U; bit < 24U; bit++) {
            GPIO_BOP(port) = pin;
            for(d = 0U; d < WS2812_T0H; d++) { __NOP(); }
            GPIO_BC(port)  = pin;
            for(d = 0U; d < WS2812_T0L; d++) { __NOP(); }
        }
    }

    /* Final reset */
    for(d = 0U; d < WS2812_RST; d++) { __NOP(); }
    GPIO_BOP(port) = pin;

    taskEXIT_CRITICAL();
}

uint8_t ws2812_is_inited(void)
{
    return s_ws2812.inited;
}
