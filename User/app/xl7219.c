#include "xl7219.h"
#include <stddef.h>

#define XL7219_SPI_TIMEOUT 0x40000U

#define XL7219_REG_DIGIT0       0x01U
#define XL7219_REG_DECODE_MODE  0x09U
#define XL7219_REG_INTENSITY    0x0AU
#define XL7219_REG_SCAN_LIMIT   0x0BU
#define XL7219_REG_SHUTDOWN     0x0CU
#define XL7219_REG_DISPLAY_TEST 0x0FU

typedef struct {
    xl7219_config_t config;
    uint8_t inited;
    uint8_t frame[8];
} xl7219_context_t;

static xl7219_context_t s_xl7219;

static int32_t xl7219_config_valid(const xl7219_config_t *config)
{
    if(NULL == config) {
        return -1;
    }

    if((0U == config->spi_periph) || (0U == config->spi_rcu)) {
        return -2;
    }

    if((0U == config->gpio_port) || (0U == config->gpio_rcu) ||
       (0U == config->pin_sck) || (0U == config->pin_mosi) || (0U == config->pin_cs)) {
        return -3;
    }

    if(0U == config->spi_prescaler) {
        return -4;
    }

    return 0;
}

static void xl7219_cs_high(void)
{
    gpio_bit_set(s_xl7219.config.gpio_port, s_xl7219.config.pin_cs);
}

static void xl7219_cs_low(void)
{
    gpio_bit_reset(s_xl7219.config.gpio_port, s_xl7219.config.pin_cs);
}

static int32_t xl7219_wait_tbe(void)
{
    uint32_t timeout = XL7219_SPI_TIMEOUT;

    while((RESET == spi_i2s_flag_get(s_xl7219.config.spi_periph, SPI_FLAG_TBE)) && (timeout > 0U)) {
        timeout--;
    }
    if(0U == timeout) {
        return -11;
    }
    return 0;
}

static int32_t xl7219_wait_not_busy(void)
{
    uint32_t timeout = XL7219_SPI_TIMEOUT;

    while((SET == spi_i2s_flag_get(s_xl7219.config.spi_periph, SPI_FLAG_TRANS)) && (timeout > 0U)) {
        timeout--;
    }
    if(0U == timeout) {
        return -12;
    }
    return 0;
}

int32_t xl7219_init(const xl7219_config_t *config)
{
    spi_parameter_struct spi_init_struct;
    int32_t ret;

    ret = xl7219_config_valid(config);
    if(ret != 0) {
        return ret;
    }

    s_xl7219.config = *config;

    rcu_periph_clock_enable(s_xl7219.config.gpio_rcu);
    rcu_periph_clock_enable(s_xl7219.config.spi_rcu);

    gpio_af_set(s_xl7219.config.gpio_port,
                s_xl7219.config.gpio_af,
                s_xl7219.config.pin_sck | s_xl7219.config.pin_mosi);
    gpio_mode_set(s_xl7219.config.gpio_port,
                  GPIO_MODE_AF,
                  GPIO_PUPD_NONE,
                  s_xl7219.config.pin_sck | s_xl7219.config.pin_mosi);
    gpio_output_options_set(s_xl7219.config.gpio_port,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            s_xl7219.config.pin_sck | s_xl7219.config.pin_mosi);

    gpio_mode_set(s_xl7219.config.gpio_port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, s_xl7219.config.pin_cs);
    gpio_output_options_set(s_xl7219.config.gpio_port, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, s_xl7219.config.pin_cs);
    xl7219_cs_high();

    spi_i2s_deinit(s_xl7219.config.spi_periph);
    spi_struct_para_init(&spi_init_struct);
    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.endian = SPI_ENDIAN_MSB;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi_init_struct.prescale = s_xl7219.config.spi_prescaler;
    spi_init(s_xl7219.config.spi_periph, &spi_init_struct);
    spi_enable(s_xl7219.config.spi_periph);

    s_xl7219.inited = 1U;
    xl7219_clear();
    (void)xl7219_set_decode_mode(0x00U);
    (void)xl7219_set_intensity(0x04U);
    (void)xl7219_set_scan_limit(0x07U);
    (void)xl7219_set_display_test(0U);
    (void)xl7219_set_shutdown(1U);

    return 0;
}

int32_t xl7219_write_register(uint8_t reg, uint8_t value)
{
    int32_t ret;

    if(0U == s_xl7219.inited) {
        return -1;
    }

    xl7219_cs_low();

    ret = xl7219_wait_tbe();
    if(ret != 0) {
        xl7219_cs_high();
        return ret;
    }
    spi_i2s_data_transmit(s_xl7219.config.spi_periph, reg);

    ret = xl7219_wait_tbe();
    if(ret != 0) {
        xl7219_cs_high();
        return ret;
    }
    spi_i2s_data_transmit(s_xl7219.config.spi_periph, value);

    ret = xl7219_wait_not_busy();
    xl7219_cs_high();
    return ret;
}

int32_t xl7219_set_decode_mode(uint8_t mode)
{
    return xl7219_write_register(XL7219_REG_DECODE_MODE, mode);
}

int32_t xl7219_set_intensity(uint8_t level)
{
    level &= 0x0FU;
    return xl7219_write_register(XL7219_REG_INTENSITY, level);
}

int32_t xl7219_set_scan_limit(uint8_t limit)
{
    if(limit > 7U) {
        limit = 7U;
    }
    return xl7219_write_register(XL7219_REG_SCAN_LIMIT, limit);
}

int32_t xl7219_set_shutdown(uint8_t normal_on)
{
    return xl7219_write_register(XL7219_REG_SHUTDOWN, (normal_on != 0U) ? 0x01U : 0x00U);
}

int32_t xl7219_set_display_test(uint8_t enable)
{
    return xl7219_write_register(XL7219_REG_DISPLAY_TEST, (enable != 0U) ? 0x01U : 0x00U);
}

int32_t xl7219_write_row(uint8_t row_idx, uint8_t bits)
{
    if(row_idx >= 8U) {
        return -2;
    }

    s_xl7219.frame[row_idx] = bits;
    return xl7219_write_register((uint8_t)(XL7219_REG_DIGIT0 + row_idx), bits);
}

int32_t xl7219_write_frame(const uint8_t rows[8])
{
    uint8_t i;
    int32_t ret;

    if(NULL == rows) {
        return -3;
    }

    for(i = 0U; i < 8U; i++) {
        ret = xl7219_write_row(i, rows[i]);
        if(ret != 0) {
            return ret;
        }
    }

    return 0;
}

void xl7219_clear(void)
{
    uint8_t i;

    if(0U == s_xl7219.inited) {
        return;
    }

    for(i = 0U; i < 8U; i++) {
        (void)xl7219_write_row(i, 0x00U);
    }
}

uint8_t xl7219_is_inited(void)
{
    return s_xl7219.inited;
}
