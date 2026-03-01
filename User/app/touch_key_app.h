#ifndef TOUCH_KEY_APP_H
#define TOUCH_KEY_APP_H

#include "touch_key.h"
#include <stdint.h>

#ifndef TOUCH_KEY_APP_I2C_PERIPH
#define TOUCH_KEY_APP_I2C_PERIPH I2C1
#endif

#ifndef TOUCH_KEY_APP_I2C_RCU
#define TOUCH_KEY_APP_I2C_RCU RCU_I2C1
#endif

#ifndef TOUCH_KEY_APP_I2C_GPIO_PORT
#define TOUCH_KEY_APP_I2C_GPIO_PORT GPIOB
#endif

#ifndef TOUCH_KEY_APP_I2C_GPIO_RCU
#define TOUCH_KEY_APP_I2C_GPIO_RCU RCU_GPIOB
#endif

#ifndef TOUCH_KEY_APP_I2C_SCL_PIN
#define TOUCH_KEY_APP_I2C_SCL_PIN GPIO_PIN_10
#endif

#ifndef TOUCH_KEY_APP_I2C_SDA_PIN
#define TOUCH_KEY_APP_I2C_SDA_PIN GPIO_PIN_11
#endif

#ifndef TOUCH_KEY_APP_I2C_GPIO_AF
#define TOUCH_KEY_APP_I2C_GPIO_AF GPIO_AF_4
#endif

#ifndef TOUCH_KEY_APP_I2C_SPEED
#define TOUCH_KEY_APP_I2C_SPEED 400000U
#endif

#ifndef TOUCH_KEY_APP_I2C_ADDR_7BIT
#define TOUCH_KEY_APP_I2C_ADDR_7BIT 0x40U
#endif

#ifndef TOUCH_KEY_APP_REG_OUTPUT0
#define TOUCH_KEY_APP_REG_OUTPUT0 0x08U
#endif

#ifndef TOUCH_KEY_APP_REG_OUTPUT1
#define TOUCH_KEY_APP_REG_OUTPUT1 0x09U
#endif

#ifndef TOUCH_KEY_APP_KEY_ACTIVE_HIGH
#define TOUCH_KEY_APP_KEY_ACTIVE_HIGH 1U
#endif

#ifndef TOUCH_KEY_APP_OUT0_BIT_REVERSED
#define TOUCH_KEY_APP_OUT0_BIT_REVERSED 1U
#endif

#ifndef TOUCH_KEY_APP_OUT1_USE_HIGH_NIBBLE
#define TOUCH_KEY_APP_OUT1_USE_HIGH_NIBBLE 1U
#endif

#ifndef TOUCH_KEY_APP_OUT1_BIT_REVERSED
#define TOUCH_KEY_APP_OUT1_BIT_REVERSED 1U
#endif

#ifndef TOUCH_KEY_APP_INT_GPIO_PORT
#define TOUCH_KEY_APP_INT_GPIO_PORT GPIOB
#endif

#ifndef TOUCH_KEY_APP_INT_GPIO_RCU
#define TOUCH_KEY_APP_INT_GPIO_RCU RCU_GPIOB
#endif

#ifndef TOUCH_KEY_APP_INT_PIN
#define TOUCH_KEY_APP_INT_PIN GPIO_PIN_8
#endif

#ifndef TOUCH_KEY_APP_INT_PORT_SOURCE
#define TOUCH_KEY_APP_INT_PORT_SOURCE EXTI_SOURCE_GPIOB
#endif

#ifndef TOUCH_KEY_APP_INT_PIN_SOURCE
#define TOUCH_KEY_APP_INT_PIN_SOURCE EXTI_SOURCE_PIN8
#endif

#ifndef TOUCH_KEY_APP_INT_EXTI_LINE
#define TOUCH_KEY_APP_INT_EXTI_LINE EXTI_8
#endif

#ifndef TOUCH_KEY_APP_INT_ACTIVE_HIGH
#define TOUCH_KEY_APP_INT_ACTIVE_HIGH 1U
#endif

#ifndef TOUCH_KEY_APP_IRQ_PREEMPT_PRIO
#define TOUCH_KEY_APP_IRQ_PREEMPT_PRIO 6U
#endif

#ifndef TOUCH_KEY_APP_IRQ_SUB_PRIO
#define TOUCH_KEY_APP_IRQ_SUB_PRIO 0U
#endif

#ifndef TOUCH_KEY_APP_POLL_PERIOD_MS
#define TOUCH_KEY_APP_POLL_PERIOD_MS 20U
#endif

#ifndef TOUCH_KEY_APP_MONITOR_PERIOD_MS
#define TOUCH_KEY_APP_MONITOR_PERIOD_MS 1000U
#endif

#ifndef TOUCH_KEY_APP_REPROBE_PERIOD_MS
#define TOUCH_KEY_APP_REPROBE_PERIOD_MS 1000U
#endif

#ifndef TOUCH_KEY_APP_LOG_ENABLE
#define TOUCH_KEY_APP_LOG_ENABLE 1U
#endif

typedef struct {
    uint16_t event_down_mask;
    uint16_t event_up_mask;
    uint16_t state_mask;
    uint32_t irq_count;
    uint8_t raw0;
    uint8_t raw1;
    uint8_t i2c_addr;
    uint8_t int_level;
    uint8_t online;
} touch_key_app_status_t;

extern volatile touch_key_app_status_t g_touch_key_app_status;

int32_t touch_key_app_init(void);
void touch_key_app_task(uint32_t elapsed_ms);
const touch_key_app_status_t *touch_key_app_get_status(void);
void touch_key_app_irq_handler(void);

#endif /* TOUCH_KEY_APP_H */
