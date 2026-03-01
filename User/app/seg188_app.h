#ifndef SEG188_APP_H
#define SEG188_APP_H

#include "seg188.h"
#include <stdint.h>

#ifndef SEG188_APP_GPIO_PORT
#define SEG188_APP_GPIO_PORT GPIOE
#endif

#ifndef SEG188_APP_GPIO_RCU
#define SEG188_APP_GPIO_RCU RCU_GPIOE
#endif

/* 188 module pins: LED1..LED5 */
#ifndef SEG188_APP_PIN_LED1
#define SEG188_APP_PIN_LED1 GPIO_PIN_15
#endif

#ifndef SEG188_APP_PIN_LED2
#define SEG188_APP_PIN_LED2 GPIO_PIN_13
#endif

#ifndef SEG188_APP_PIN_LED3
#define SEG188_APP_PIN_LED3 GPIO_PIN_11
#endif

#ifndef SEG188_APP_PIN_LED4
#define SEG188_APP_PIN_LED4 GPIO_PIN_9
#endif

#ifndef SEG188_APP_PIN_LED5
#define SEG188_APP_PIN_LED5 GPIO_PIN_7
#endif

#ifndef SEG188_APP_ACTIVE_LOW
#define SEG188_APP_ACTIVE_LOW 1U
#endif

#ifndef SEG188_APP_LOG_ENABLE
#define SEG188_APP_LOG_ENABLE 1U
#endif

#ifndef SEG188_APP_ICON_L1_ON
#define SEG188_APP_ICON_L1_ON 1U
#endif

#ifndef SEG188_APP_ICON_L2_ON
#define SEG188_APP_ICON_L2_ON 1U
#endif

#define SEG188_APP_STATE_OFF     0U
#define SEG188_APP_STATE_RUNNING 1U
#define SEG188_APP_STATE_PAUSED  2U

typedef struct {
    uint8_t mask;
    uint8_t mode;
    uint8_t intensity;
    uint8_t state;
} seg188_app_status_t;

extern volatile seg188_app_status_t g_seg188_app_status;

int32_t seg188_app_init(void);
void seg188_app_set_mask(uint8_t mask);
void seg188_app_update(uint32_t elapsed_ms, uint8_t mode, uint8_t intensity, uint8_t state);
const seg188_app_status_t *seg188_app_get_status(void);
void seg188_app_scan_tick(void);

/* Release all seg188 pins to input before driving a shared line (e.g. WS2812). */
void seg188_app_release(void);

#endif /* SEG188_APP_H */
