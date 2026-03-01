#include "seg188.h"

typedef struct {
    seg188_config_t config;
    uint8_t inited;
    uint8_t mask;
    uint8_t scan_phase;
    uint32_t state;
    uint32_t all_pins;
    uint32_t pins[5];
} seg188_context_t;

static seg188_context_t s_seg188;

typedef struct {
    uint8_t sink_pin_idx;
    uint32_t bit;
} seg188_phase_sink_t;

static const seg188_phase_sink_t s_phase_map[5][4] = {
    /* source: pin1 */
    {
        {1U, SEG188_BIT_A3},
        {2U, SEG188_BIT_C3},
        {3U, SEG188_BIT_E3},
        {0U, 0U}
    },
    /* source: pin2 */
    {
        {0U, SEG188_BIT_B3},
        {2U, SEG188_BIT_A2},
        {3U, SEG188_BIT_C1},
        {4U, SEG188_BIT_L2}
    },
    /* source: pin3 */
    {
        {0U, SEG188_BIT_D3},
        {1U, SEG188_BIT_B2},
        {3U, SEG188_BIT_B1},
        {4U, SEG188_BIT_L1}
    },
    /* source: pin4 */
    {
        {0U, SEG188_BIT_F3},
        {1U, SEG188_BIT_D2},
        {2U, SEG188_BIT_C2},
        {0U, 0U}
    },
    /* source: pin5 */
    {
        {0U, SEG188_BIT_G3},
        {1U, SEG188_BIT_E2},
        {2U, SEG188_BIT_F2},
        {3U, SEG188_BIT_G2}
    }
};

static const uint8_t s_phase_map_len[5] = {3U, 4U, 4U, 3U, 4U};

static int32_t seg188_config_valid(const seg188_config_t *config)
{
    if(NULL == config) {
        return -1;
    }

    if((0U == config->gpio_port) || (0U == config->gpio_rcu)) {
        return -2;
    }

    if((0U == config->pin_led1) || (0U == config->pin_led2) ||
       (0U == config->pin_led3) || (0U == config->pin_led4) ||
       (0U == config->pin_led5)) {
        return -3;
    }

    return 0;
}

static void seg188_set_input_all(void)
{
    gpio_mode_set(s_seg188.config.gpio_port, GPIO_MODE_INPUT, GPIO_PUPD_NONE, s_seg188.all_pins);
}

static void seg188_set_pin_output(uint8_t pin_idx, uint8_t high)
{
    uint32_t pin;

    if(pin_idx >= 5U) {
        return;
    }

    pin = s_seg188.pins[pin_idx];

    gpio_mode_set(s_seg188.config.gpio_port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, pin);

    if(high != 0U) {
        gpio_bit_set(s_seg188.config.gpio_port, pin);
    } else {
        gpio_bit_reset(s_seg188.config.gpio_port, pin);
    }
}

static uint8_t seg188_get_bit_from_mask(uint8_t mask, uint8_t bit_idx)
{
    return (uint8_t)((mask >> bit_idx) & 0x01U);
}

int32_t seg188_init(const seg188_config_t *config)
{
    int32_t ret;

    ret = seg188_config_valid(config);
    if(ret != 0) {
        return ret;
    }

    s_seg188.config = *config;

    s_seg188.pins[0] = s_seg188.config.pin_led1;
    s_seg188.pins[1] = s_seg188.config.pin_led2;
    s_seg188.pins[2] = s_seg188.config.pin_led3;
    s_seg188.pins[3] = s_seg188.config.pin_led4;
    s_seg188.pins[4] = s_seg188.config.pin_led5;

    rcu_periph_clock_enable(s_seg188.config.gpio_rcu);

    s_seg188.all_pins = s_seg188.config.pin_led1 |
                        s_seg188.config.pin_led2 |
                        s_seg188.config.pin_led3 |
                        s_seg188.config.pin_led4 |
                        s_seg188.config.pin_led5;

    gpio_output_options_set(s_seg188.config.gpio_port,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            s_seg188.all_pins);

    s_seg188.inited = 1U;
    s_seg188.mask = 0U;
    s_seg188.scan_phase = 0U;
    s_seg188.state = 0U;
    seg188_set_input_all();

    return 0;
}

void seg188_write_mask(uint8_t mask)
{
    uint32_t state = 0U;

    if(0U == s_seg188.inited) {
        return;
    }

    if(seg188_get_bit_from_mask(mask, 0U) != 0U) {
        state |= SEG188_BIT_A3;
    }
    if(seg188_get_bit_from_mask(mask, 1U) != 0U) {
        state |= SEG188_BIT_B3;
    }
    if(seg188_get_bit_from_mask(mask, 2U) != 0U) {
        state |= SEG188_BIT_C3;
    }
    if(seg188_get_bit_from_mask(mask, 3U) != 0U) {
        state |= SEG188_BIT_D3;
    }
    if(seg188_get_bit_from_mask(mask, 4U) != 0U) {
        state |= SEG188_BIT_E3;
    }

    s_seg188.mask = (uint8_t)(mask & 0x1FU);
    s_seg188.state = state;
}

uint8_t seg188_get_mask(void)
{
    return s_seg188.mask;
}

uint8_t seg188_is_inited(void)
{
    return s_seg188.inited;
}

void seg188_set_state(uint32_t state)
{
    if(0U == s_seg188.inited) {
        return;
    }

    s_seg188.state = state;
}

uint32_t seg188_get_state(void)
{
    return s_seg188.state;
}

void seg188_release(void)
{
    if(0U == s_seg188.inited) {
        return;
    }
    seg188_set_input_all();
}

void seg188_scan_step(void)
{
    uint8_t source_pin_idx;
    uint8_t i;
    uint8_t len;
    const seg188_phase_sink_t *phase_sinks;

    if(0U == s_seg188.inited) {
        return;
    }

    source_pin_idx = s_seg188.scan_phase;
    if(source_pin_idx >= 5U) {
        source_pin_idx = 0U;
    }

    seg188_set_input_all();
    seg188_set_pin_output(source_pin_idx, 1U);

    phase_sinks = s_phase_map[source_pin_idx];
    len = s_phase_map_len[source_pin_idx];
    for(i = 0U; i < len; i++) {
        if((s_seg188.state & phase_sinks[i].bit) != 0U) {
            seg188_set_pin_output(phase_sinks[i].sink_pin_idx, 0U);
        }
    }

    s_seg188.scan_phase++;
    if(s_seg188.scan_phase >= 5U) {
        s_seg188.scan_phase = 0U;
    }
}

