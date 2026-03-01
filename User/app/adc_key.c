#include "adc_key.h"

#define ADC_KEY_ADC_MAX 4095U
#define ADC_KEY_DEFAULT_AVG_SAMPLES 8U
#define ADC_KEY_DEFAULT_DEBOUNCE_COUNT 4U
#define ADC_KEY_DEFAULT_TIMEOUT 0x1FFFFU
#define ADC_KEY_DEFAULT_SAMPLE_TIME ADC_SAMPLETIME_480
#define ADC_KEY_DEFAULT_CLOCK ADC_ADCCK_PCLK2_DIV8

static void adc_key_busy_delay(uint32_t count)
{
    while(count > 0U) {
        count--;
        __NOP();
    }
}

static int32_t adc_key_config_valid(const adc_key_config_t *config)
{
    if(NULL == config) {
        return -1;
    }
    if((0U == config->adc_periph) || (0U == config->adc_rcu)) {
        return -2;
    }
    if((0U == config->gpio_port) || (0U == config->gpio_rcu) || (0U == config->gpio_pin)) {
        return -3;
    }
    if((NULL == config->thresholds) || (0U == config->key_count) || (config->key_count > ADC_KEY_MAX_COUNT)) {
        return -4;
    }
    return 0;
}

static void adc_key_apply_defaults(adc_key_t *handle)
{
    if(0U == handle->config.average_samples) {
        handle->config.average_samples = ADC_KEY_DEFAULT_AVG_SAMPLES;
    }
    if(0U == handle->config.debounce_count) {
        handle->config.debounce_count = ADC_KEY_DEFAULT_DEBOUNCE_COUNT;
    }
    if(0U == handle->config.adc_timeout_cycles) {
        handle->config.adc_timeout_cycles = ADC_KEY_DEFAULT_TIMEOUT;
    }
    if(0U == handle->config.sample_time) {
        handle->config.sample_time = ADC_KEY_DEFAULT_SAMPLE_TIME;
    }
    if(0U == handle->config.adc_clock) {
        handle->config.adc_clock = ADC_KEY_DEFAULT_CLOCK;
    }
}

static uint16_t adc_key_sample_once(adc_key_t *handle)
{
    uint32_t timeout = handle->config.adc_timeout_cycles;

    adc_flag_clear(handle->config.adc_periph, ADC_FLAG_EOC);
    adc_software_trigger_enable(handle->config.adc_periph, ADC_ROUTINE_CHANNEL);

    while((RESET == adc_flag_get(handle->config.adc_periph, ADC_FLAG_EOC)) && (timeout > 0U)) {
        timeout--;
    }

    if(0U == timeout) {
        return ADC_KEY_ADC_MAX;
    }

    return adc_routine_data_read(handle->config.adc_periph);
}

uint16_t adc_key_read_raw(adc_key_t *handle)
{
    uint32_t sum = 0U;
    uint32_t i = 0U;

    if(NULL == handle) {
        return ADC_KEY_ADC_MAX;
    }

    for(i = 0U; i < handle->config.average_samples; i++) {
        sum += adc_key_sample_once(handle);
    }

    handle->raw_cache = (uint16_t)(sum / handle->config.average_samples);
    return handle->raw_cache;
}

adc_key_id_t adc_key_decode(const adc_key_t *handle, uint16_t raw)
{
    uint8_t idx = 0U;

    if((NULL == handle) || (NULL == handle->config.thresholds)) {
        return ADC_KEY_ID_NONE;
    }

    for(idx = 0U; idx < handle->config.key_count; idx++) {
        if(raw < handle->config.thresholds[idx]) {
            return (adc_key_id_t)(idx + 1U);
        }
    }

    return ADC_KEY_ID_NONE;
}

int32_t adc_key_init(adc_key_t *handle, const adc_key_config_t *config)
{
    int32_t ret;

    if(NULL == handle) {
        return -10;
    }

    ret = adc_key_config_valid(config);
    if(ret != 0) {
        return ret;
    }

    handle->config = *config;
    handle->stable_key = ADC_KEY_ID_NONE;
    handle->last_sample_key = ADC_KEY_ID_NONE;
    handle->stable_count = 0U;
    handle->raw_cache = ADC_KEY_ADC_MAX;

    adc_key_apply_defaults(handle);

    rcu_periph_clock_enable(handle->config.gpio_rcu);
    rcu_periph_clock_enable(handle->config.adc_rcu);

    gpio_mode_set(handle->config.gpio_port, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, handle->config.gpio_pin);

    adc_clock_config(handle->config.adc_clock);
    adc_sync_mode_config(ADC_SYNC_MODE_INDEPENDENT);
    adc_special_function_config(handle->config.adc_periph, ADC_SCAN_MODE, DISABLE);
    adc_special_function_config(handle->config.adc_periph, ADC_CONTINUOUS_MODE, DISABLE);
    adc_data_alignment_config(handle->config.adc_periph, ADC_DATAALIGN_RIGHT);
    adc_resolution_config(handle->config.adc_periph, ADC_RESOLUTION_12B);
    adc_end_of_conversion_config(handle->config.adc_periph, ADC_EOC_SET_CONVERSION);
    adc_external_trigger_config(handle->config.adc_periph, ADC_ROUTINE_CHANNEL, EXTERNAL_TRIGGER_DISABLE);
    adc_channel_length_config(handle->config.adc_periph, ADC_ROUTINE_CHANNEL, 1U);
    adc_routine_channel_config(handle->config.adc_periph, 0U, handle->config.adc_channel, handle->config.sample_time);
    adc_enable(handle->config.adc_periph);
    adc_key_busy_delay(2000U);
    adc_calibration_enable(handle->config.adc_periph);

    handle->raw_cache = adc_key_read_raw(handle);
    handle->last_sample_key = adc_key_decode(handle, handle->raw_cache);
    handle->stable_key = handle->last_sample_key;

    return 0;
}

adc_key_report_t adc_key_poll(adc_key_t *handle)
{
    adc_key_report_t report = {0};
    adc_key_id_t sampled_key;
    adc_key_id_t old_stable;

    if(NULL == handle) {
        return report;
    }

    report.raw = adc_key_read_raw(handle);
    sampled_key = adc_key_decode(handle, report.raw);

    if(sampled_key == handle->last_sample_key) {
        if(handle->stable_count < 0xFFU) {
            handle->stable_count++;
        }
    } else {
        handle->last_sample_key = sampled_key;
        handle->stable_count = 1U;
    }

    old_stable = handle->stable_key;
    if((handle->stable_count >= handle->config.debounce_count) && (sampled_key != old_stable)) {
        handle->stable_key = sampled_key;

        if((ADC_KEY_ID_NONE == old_stable) && (ADC_KEY_ID_NONE != sampled_key)) {
            report.key_down = sampled_key;
        } else if((ADC_KEY_ID_NONE != old_stable) && (ADC_KEY_ID_NONE == sampled_key)) {
            report.key_up = old_stable;
        } else if((ADC_KEY_ID_NONE != old_stable) && (ADC_KEY_ID_NONE != sampled_key)) {
            report.key_up = old_stable;
            report.key_down = sampled_key;
        }
    }

    report.stable_key = handle->stable_key;
    return report;
}

adc_key_id_t adc_key_get_state(const adc_key_t *handle)
{
    if(NULL == handle) {
        return ADC_KEY_ID_NONE;
    }
    return handle->stable_key;
}

uint16_t adc_key_get_raw(const adc_key_t *handle)
{
    if(NULL == handle) {
        return ADC_KEY_ADC_MAX;
    }
    return handle->raw_cache;
}
