#ifndef ADC_KEY_H
#define ADC_KEY_H

#include "gd32f4xx.h"
#include <stdint.h>

/* Maximum key count supported by one ADC ladder. */
#define ADC_KEY_MAX_COUNT 8U

/* Key id: 0 means released/no key; 1..N are ladder keys. */
typedef uint8_t adc_key_id_t;
#define ADC_KEY_ID_NONE ((adc_key_id_t)0U)

/* Convenience aliases for common 3-key ladders. */
#define ADC_KEY_SW1 ((adc_key_id_t)1U)
#define ADC_KEY_SW2 ((adc_key_id_t)2U)
#define ADC_KEY_SW3 ((adc_key_id_t)3U)

typedef struct {
    uint32_t adc_periph;
    uint32_t adc_rcu;
    uint32_t gpio_port;
    uint32_t gpio_rcu;
    uint32_t gpio_pin;
    uint8_t adc_channel;
    uint32_t sample_time;
    uint32_t adc_clock;
    const uint16_t *thresholds;
    uint8_t key_count;
    uint8_t average_samples;
    uint8_t debounce_count;
    uint32_t adc_timeout_cycles;
} adc_key_config_t;

typedef struct {
    adc_key_id_t key_down;
    adc_key_id_t key_up;
    adc_key_id_t stable_key;
    uint16_t raw;
} adc_key_report_t;

typedef struct {
    adc_key_config_t config;
    adc_key_id_t stable_key;
    adc_key_id_t last_sample_key;
    uint8_t stable_count;
    uint16_t raw_cache;
} adc_key_t;

/*
 * thresholds array format:
 * thresholds[0] = border between key1 and key2
 * thresholds[1] = border between key2 and key3
 * ...
 * thresholds[key_count-1] = border between keyN and release
 */
int32_t adc_key_init(adc_key_t *handle, const adc_key_config_t *config);
adc_key_report_t adc_key_poll(adc_key_t *handle);
uint16_t adc_key_read_raw(adc_key_t *handle);
adc_key_id_t adc_key_decode(const adc_key_t *handle, uint16_t raw);
adc_key_id_t adc_key_get_state(const adc_key_t *handle);
uint16_t adc_key_get_raw(const adc_key_t *handle);

#endif /* ADC_KEY_H */
