#ifndef XL7219_H
#define XL7219_H

#include "gd32f4xx.h"
#include <stdint.h>

typedef struct {
    uint32_t spi_periph;
    uint32_t spi_rcu;
    uint32_t gpio_port;
    uint32_t gpio_rcu;
    uint32_t pin_sck;
    uint32_t pin_mosi;
    uint32_t pin_cs;
    uint8_t gpio_af;
    uint32_t spi_prescaler;
} xl7219_config_t;

int32_t xl7219_init(const xl7219_config_t *config);
int32_t xl7219_write_register(uint8_t reg, uint8_t value);
int32_t xl7219_set_decode_mode(uint8_t mode);
int32_t xl7219_set_intensity(uint8_t level);
int32_t xl7219_set_scan_limit(uint8_t limit);
int32_t xl7219_set_shutdown(uint8_t normal_on);
int32_t xl7219_set_display_test(uint8_t enable);
int32_t xl7219_write_row(uint8_t row_idx, uint8_t bits);
int32_t xl7219_write_frame(const uint8_t rows[8]);
void xl7219_clear(void);
uint8_t xl7219_is_inited(void);

#endif /* XL7219_H */
