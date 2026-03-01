#ifndef OLED_I2C_H
#define OLED_I2C_H

#include "gd32f4xx.h"
#include <stdint.h>

/* Default wiring: I2C0, PB6=SCL, PB7=SDA, SSD1306 0x3C. */
#ifndef OLED_I2C_PERIPH
#define OLED_I2C_PERIPH I2C0
#endif

#ifndef OLED_I2C_RCU
#define OLED_I2C_RCU RCU_I2C0
#endif

#ifndef OLED_I2C_GPIO_PORT
#define OLED_I2C_GPIO_PORT GPIOB
#endif

#ifndef OLED_I2C_GPIO_RCU
#define OLED_I2C_GPIO_RCU RCU_GPIOB
#endif

#ifndef OLED_I2C_SCL_PIN
#define OLED_I2C_SCL_PIN GPIO_PIN_6
#endif

#ifndef OLED_I2C_SDA_PIN
#define OLED_I2C_SDA_PIN GPIO_PIN_7
#endif

#ifndef OLED_I2C_GPIO_AF
#define OLED_I2C_GPIO_AF GPIO_AF_4
#endif

#ifndef OLED_I2C_SPEED
#define OLED_I2C_SPEED 400000U
#endif

#ifndef OLED_I2C_ADDR_7BIT
#define OLED_I2C_ADDR_7BIT 0x3CU
#endif

#ifndef OLED_WIDTH
#define OLED_WIDTH 128U
#endif

#ifndef OLED_HEIGHT
#define OLED_HEIGHT 64U
#endif

int32_t oled_i2c_init(void);
int32_t oled_i2c_fill(uint8_t value);
int32_t oled_i2c_clear(void);
int32_t oled_i2c_display_on(void);
int32_t oled_i2c_display_off(void);
int32_t oled_i2c_draw_text_line(uint8_t line, const char *text);

#endif /* OLED_I2C_H */
