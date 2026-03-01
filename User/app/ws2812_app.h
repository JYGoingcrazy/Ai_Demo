#ifndef WS2812_APP_H
#define WS2812_APP_H

#include "ws2812.h"
#include <stdint.h>

/* ---- Hardware configuration (override before including if needed) -------- */

#ifndef WS2812_APP_GPIO_PORT
#define WS2812_APP_GPIO_PORT  GPIOB
#endif

#ifndef WS2812_APP_GPIO_RCU
#define WS2812_APP_GPIO_RCU   RCU_GPIOB
#endif

#ifndef WS2812_APP_PIN
#define WS2812_APP_PIN        GPIO_PIN_15
#endif

/* Number of WS2812 LEDs in the chain */
#ifndef WS2812_APP_LED_COUNT
#define WS2812_APP_LED_COUNT  4U
#endif

/* Enable UART log output */
#ifndef WS2812_APP_LOG_ENABLE
#define WS2812_APP_LOG_ENABLE 1U
#endif

/* Boot colour shown after init (R, G, B  0-255) */
#ifndef WS2812_APP_BOOT_R
#define WS2812_APP_BOOT_R 0U
#endif
#ifndef WS2812_APP_BOOT_G
#define WS2812_APP_BOOT_G 30U
#endif
#ifndef WS2812_APP_BOOT_B
#define WS2812_APP_BOOT_B 0U
#endif

/* ---- API ----------------------------------------------------------------- */

int32_t ws2812_app_init(void);
void    ws2812_app_task(uint32_t elapsed_ms);

/* Set all LEDs to one colour and push to hardware immediately */
int32_t ws2812_app_set_all(uint8_t r, uint8_t g, uint8_t b);

/* Update one LED in the local frame buffer (does NOT send to hardware) */
int32_t ws2812_app_set_led(uint32_t idx, uint8_t r, uint8_t g, uint8_t b);

/* Push the current frame buffer to the LED chain */
int32_t ws2812_app_show(void);

#endif /* WS2812_APP_H */
