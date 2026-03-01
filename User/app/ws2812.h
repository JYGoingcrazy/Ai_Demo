#ifndef WS2812_H
#define WS2812_H

#include "gd32f4xx.h"
#include <stdint.h>

/* CPU clock in Hz – must match SystemCoreClock for correct DWT timing. */
#ifndef WS2812_CPU_HZ
#define WS2812_CPU_HZ 168000000UL
#endif

typedef struct {
    uint32_t gpio_port;   /* e.g. GPIOB          */
    uint32_t gpio_rcu;    /* e.g. RCU_GPIOB      */
    uint32_t pin;         /* e.g. GPIO_PIN_15    */
    uint32_t led_count;   /* number of LEDs in chain */
} ws2812_config_t;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ws2812_color_t;

int32_t ws2812_init(const ws2812_config_t *config);

/*
 * Write `count` colours to the LED chain.
 * Uses FreeRTOS critical section internally; safe to call from a task.
 * count is clamped to config.led_count if larger.
 */
int32_t ws2812_write(const ws2812_color_t *colors, uint32_t count);

/* Send all-zero (off) to every LED in the chain. */
void ws2812_clear(void);

uint8_t ws2812_is_inited(void);

#endif /* WS2812_H */
