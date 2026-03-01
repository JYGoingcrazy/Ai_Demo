#ifndef SEG188_H
#define SEG188_H

#include "gd32f4xx.h"
#include <stdint.h>

typedef struct {
    uint32_t gpio_port;
    uint32_t gpio_rcu;
    uint32_t pin_led1;
    uint32_t pin_led2;
    uint32_t pin_led3;
    uint32_t pin_led4;
    uint32_t pin_led5;
    uint8_t active_low;
} seg188_config_t;

/* Digit 3 segments */
#define SEG188_BIT_A3 (1UL << 0)
#define SEG188_BIT_B3 (1UL << 1)
#define SEG188_BIT_C3 (1UL << 2)
#define SEG188_BIT_D3 (1UL << 3)
#define SEG188_BIT_E3 (1UL << 4)
#define SEG188_BIT_F3 (1UL << 5)
#define SEG188_BIT_G3 (1UL << 6)

/* Digit 2 segments */
#define SEG188_BIT_A2 (1UL << 7)
#define SEG188_BIT_B2 (1UL << 8)
#define SEG188_BIT_C2 (1UL << 9)
#define SEG188_BIT_D2 (1UL << 10)
#define SEG188_BIT_E2 (1UL << 11)
#define SEG188_BIT_F2 (1UL << 12)
#define SEG188_BIT_G2 (1UL << 13)

/* Digit 1 segments (hundreds: only "1") */
#define SEG188_BIT_B1 (1UL << 14)
#define SEG188_BIT_C1 (1UL << 15)

/* Extra icons */
#define SEG188_BIT_L1 (1UL << 16)
#define SEG188_BIT_L2 (1UL << 17)

int32_t seg188_init(const seg188_config_t *config);
void seg188_write_mask(uint8_t mask);
uint8_t seg188_get_mask(void);
uint8_t seg188_is_inited(void);
void seg188_set_state(uint32_t state);
uint32_t seg188_get_state(void);
void seg188_scan_step(void);

/* Release all charlieplex pins to input (high-Z). Call before driving a
 * shared line (e.g. WS2812 DIN) to prevent seg188 from interfering. */
void seg188_release(void);

#endif /* SEG188_H */

