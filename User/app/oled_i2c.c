#include "oled_i2c.h"

#define OLED_I2C_TIMEOUT 0x20000U
#define OLED_CTRL_CMD 0x00U
#define OLED_CTRL_DATA 0x40U
#define OLED_PAGES (OLED_HEIGHT / 8U)

static void oled_i2c_busy_delay(uint32_t count)
{
    while(count > 0U) {
        count--;
        __NOP();
    }
}

static int32_t oled_i2c_wait_flag(i2c_flag_enum flag)
{
    uint32_t timeout = OLED_I2C_TIMEOUT;

    while((RESET == i2c_flag_get(OLED_I2C_PERIPH, flag)) && (timeout > 0U)) {
        if(SET == i2c_flag_get(OLED_I2C_PERIPH, I2C_FLAG_AERR)) {
            i2c_flag_clear(OLED_I2C_PERIPH, I2C_FLAG_AERR);
            return -11;
        }
        if(SET == i2c_flag_get(OLED_I2C_PERIPH, I2C_FLAG_BERR)) {
            i2c_flag_clear(OLED_I2C_PERIPH, I2C_FLAG_BERR);
            return -12;
        }
        if(SET == i2c_flag_get(OLED_I2C_PERIPH, I2C_FLAG_LOSTARB)) {
            i2c_flag_clear(OLED_I2C_PERIPH, I2C_FLAG_LOSTARB);
            return -13;
        }
        timeout--;
    }

    if(0U == timeout) {
        return -10;
    }
    return 0;
}

static int32_t oled_i2c_write(uint8_t control, const uint8_t *data, uint16_t length)
{
    uint16_t i = 0U;
    int32_t ret;
    uint8_t addr = (uint8_t)(OLED_I2C_ADDR_7BIT << 1);

    if((NULL == data) || (0U == length)) {
        return -1;
    }

    /* Wait bus idle */
    {
        uint32_t timeout = OLED_I2C_TIMEOUT;
        while((SET == i2c_flag_get(OLED_I2C_PERIPH, I2C_FLAG_I2CBSY)) && (timeout > 0U)) {
            timeout--;
        }
        if(0U == timeout) {
            return -2;
        }
    }

    i2c_start_on_bus(OLED_I2C_PERIPH);
    ret = oled_i2c_wait_flag(I2C_FLAG_SBSEND);
    if(ret != 0) {
        i2c_stop_on_bus(OLED_I2C_PERIPH);
        return ret;
    }

    i2c_master_addressing(OLED_I2C_PERIPH, addr, I2C_TRANSMITTER);
    ret = oled_i2c_wait_flag(I2C_FLAG_ADDSEND);
    if(ret != 0) {
        i2c_stop_on_bus(OLED_I2C_PERIPH);
        return ret;
    }
    i2c_flag_clear(OLED_I2C_PERIPH, I2C_FLAG_ADDSEND);

    ret = oled_i2c_wait_flag(I2C_FLAG_TBE);
    if(ret != 0) {
        i2c_stop_on_bus(OLED_I2C_PERIPH);
        return ret;
    }
    i2c_data_transmit(OLED_I2C_PERIPH, control);

    for(i = 0U; i < length; i++) {
        ret = oled_i2c_wait_flag(I2C_FLAG_TBE);
        if(ret != 0) {
            i2c_stop_on_bus(OLED_I2C_PERIPH);
            return ret;
        }
        i2c_data_transmit(OLED_I2C_PERIPH, data[i]);
    }

    ret = oled_i2c_wait_flag(I2C_FLAG_BTC);
    i2c_stop_on_bus(OLED_I2C_PERIPH);
    return ret;
}

static int32_t oled_i2c_write_cmd(uint8_t cmd)
{
    return oled_i2c_write(OLED_CTRL_CMD, &cmd, 1U);
}

int32_t oled_i2c_fill(uint8_t value)
{
    uint8_t page = 0U;
    uint8_t data_buf[OLED_WIDTH];
    int32_t ret;
    uint16_t i;

    for(i = 0U; i < OLED_WIDTH; i++) {
        data_buf[i] = value;
    }

    for(page = 0U; page < OLED_PAGES; page++) {
        ret = oled_i2c_write_cmd((uint8_t)(0xB0U + page));
        if(ret != 0) {
            return ret;
        }
        ret = oled_i2c_write_cmd(0x00U);
        if(ret != 0) {
            return ret;
        }
        ret = oled_i2c_write_cmd(0x10U);
        if(ret != 0) {
            return ret;
        }
        ret = oled_i2c_write(OLED_CTRL_DATA, data_buf, OLED_WIDTH);
        if(ret != 0) {
            return ret;
        }
    }

    return 0;
}

int32_t oled_i2c_clear(void)
{
    return oled_i2c_fill(0x00U);
}

int32_t oled_i2c_display_on(void)
{
    return oled_i2c_write_cmd(0xAFU);
}

int32_t oled_i2c_display_off(void)
{
    return oled_i2c_write_cmd(0xAEU);
}

int32_t oled_i2c_init(void)
{
    static const uint8_t init_cmds[] = {
        0xAEU,       /* display off */
        0xD5U, 0x80U,/* clock divide */
        0xA8U, 0x3FU,/* mux ratio 1/64 */
        0xD3U, 0x00U,/* display offset */
        0x40U,       /* start line */
        0x8DU, 0x14U,/* charge pump on */
        0x20U, 0x00U,/* horizontal addressing mode */
        0xA1U,       /* segment remap */
        0xC8U,       /* COM scan dec */
        0xDAU, 0x12U,/* COM pins */
        0x81U, 0xCFU,/* contrast */
        0xD9U, 0xF1U,/* pre-charge */
        0xDBU, 0x40U,/* vcomh */
        0xA4U,       /* entire display on follows RAM */
        0xA6U,       /* normal display */
        0x2EU,       /* deactivate scroll */
        0xAFU        /* display on */
    };
    uint32_t i;
    int32_t ret;

    rcu_periph_clock_enable(OLED_I2C_GPIO_RCU);
    rcu_periph_clock_enable(OLED_I2C_RCU);

    gpio_af_set(OLED_I2C_GPIO_PORT, OLED_I2C_GPIO_AF, OLED_I2C_SCL_PIN | OLED_I2C_SDA_PIN);
    gpio_mode_set(OLED_I2C_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, OLED_I2C_SCL_PIN | OLED_I2C_SDA_PIN);
    gpio_output_options_set(OLED_I2C_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, OLED_I2C_SCL_PIN | OLED_I2C_SDA_PIN);

    i2c_deinit(OLED_I2C_PERIPH);
    i2c_clock_config(OLED_I2C_PERIPH, OLED_I2C_SPEED, I2C_DTCY_2);
    i2c_mode_addr_config(OLED_I2C_PERIPH, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, 0x00U);
    i2c_ack_config(OLED_I2C_PERIPH, I2C_ACK_DISABLE);
    i2c_enable(OLED_I2C_PERIPH);

    oled_i2c_busy_delay(60000U);

    for(i = 0U; i < (sizeof(init_cmds) / sizeof(init_cmds[0])); i++) {
        ret = oled_i2c_write_cmd(init_cmds[i]);
        if(ret != 0) {
            return ret;
        }
    }

    return oled_i2c_clear();
}
