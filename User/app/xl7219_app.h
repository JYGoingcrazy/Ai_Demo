#ifndef XL7219_APP_H
#define XL7219_APP_H

#include "xl7219.h"
#include <stdint.h>

#ifndef XL7219_APP_SPI_PERIPH
#define XL7219_APP_SPI_PERIPH SPI0
#endif

#ifndef XL7219_APP_SPI_RCU
#define XL7219_APP_SPI_RCU RCU_SPI0
#endif

#ifndef XL7219_APP_GPIO_PORT
#define XL7219_APP_GPIO_PORT GPIOA
#endif

#ifndef XL7219_APP_GPIO_RCU
#define XL7219_APP_GPIO_RCU RCU_GPIOA
#endif

#ifndef XL7219_APP_PIN_CLK
#define XL7219_APP_PIN_CLK GPIO_PIN_5
#endif

#ifndef XL7219_APP_PIN_DIN
#define XL7219_APP_PIN_DIN GPIO_PIN_7
#endif

#ifndef XL7219_APP_PIN_CS
#define XL7219_APP_PIN_CS GPIO_PIN_6
#endif

#ifndef XL7219_APP_GPIO_AF
#define XL7219_APP_GPIO_AF GPIO_AF_5
#endif

#ifndef XL7219_APP_SPI_PRESCALER
#define XL7219_APP_SPI_PRESCALER SPI_PSC_32
#endif

#ifndef XL7219_APP_BRIGHTNESS
#define XL7219_APP_BRIGHTNESS 15U
#endif

#ifndef XL7219_APP_LOG_ENABLE
#define XL7219_APP_LOG_ENABLE 1U
#endif

/* Diagnostic mode: 1=force display-test(all LEDs on), 0=show boot frame. */
#ifndef XL7219_APP_BOOT_DISPLAY_TEST
#define XL7219_APP_BOOT_DISPLAY_TEST 1U
#endif

typedef struct {
    uint8_t inited;
    uint8_t brightness;
    uint8_t frame[8];
} xl7219_app_status_t;

extern volatile xl7219_app_status_t g_xl7219_app_status;

int32_t xl7219_app_init(void);
void xl7219_app_task(uint32_t elapsed_ms);
const xl7219_app_status_t *xl7219_app_get_status(void);

#endif /* XL7219_APP_H */
