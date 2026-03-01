#include "adc_key_app.h"
#include "log_uart.h"

static const uint16_t s_adc_key_thresholds[3] = {
    ADC_KEY_APP_BORDER_SW1_SW2,
    ADC_KEY_APP_BORDER_SW2_SW3,
    ADC_KEY_APP_BORDER_SW3_RELEASE
};

static const adc_key_config_t s_adc_key_config = {
    .adc_periph = ADC_KEY_APP_ADC_PERIPH,
    .adc_rcu = ADC_KEY_APP_ADC_RCU,
    .gpio_port = ADC_KEY_APP_GPIO_PORT,
    .gpio_rcu = ADC_KEY_APP_GPIO_RCU,
    .gpio_pin = ADC_KEY_APP_GPIO_PIN,
    .adc_channel = ADC_KEY_APP_ADC_CHANNEL,
    .sample_time = ADC_KEY_APP_SAMPLE_TIME,
    .adc_clock = ADC_KEY_APP_ADC_CLOCK,
    .thresholds = s_adc_key_thresholds,
    .key_count = 3U,
    .average_samples = ADC_KEY_APP_AVG_SAMPLES,
    .debounce_count = ADC_KEY_APP_DEBOUNCE_COUNT,
    .adc_timeout_cycles = ADC_KEY_APP_ADC_TIMEOUT
};

volatile adc_key_app_status_t g_adc_key_app_status = {
    .event_down = ADC_KEY_ID_NONE,
    .event_up = ADC_KEY_ID_NONE,
    .state = ADC_KEY_ID_NONE,
    .raw = 0U
};

static adc_key_t s_adc_key_handle;
static adc_key_id_t s_last_state = ADC_KEY_ID_NONE;
static uint32_t s_log_elapsed_ms = 0U;

static void adc_key_app_log_status(const char *tag, adc_key_id_t key, uint16_t raw)
{
#if ADC_KEY_APP_LOG_ENABLE
    log_uart_write_str(tag);
    log_uart_write_str(" key=");
    log_uart_write_str(adc_key_app_key_name(key));
    log_uart_write_str(" raw=");
    log_uart_write_u32(raw);
    log_uart_write_str("\r\n");
#else
    (void)tag;
    (void)key;
    (void)raw;
#endif
}

const char *adc_key_app_key_name(adc_key_id_t key)
{
    switch(key) {
    case ADC_KEY_SW1:
        return "SW1";
    case ADC_KEY_SW2:
        return "SW2";
    case ADC_KEY_SW3:
        return "SW3";
    case ADC_KEY_ID_NONE:
    default:
        return "NONE";
    }
}

int32_t adc_key_app_init(void)
{
    int32_t ret;

#if ADC_KEY_APP_LOG_ENABLE
    log_uart_init(ADC_KEY_APP_LOG_BAUDRATE);
    log_uart_write_line("boot: adc-key app started");
#endif

    ret = adc_key_init(&s_adc_key_handle, &s_adc_key_config);
    if(ret != 0) {
#if ADC_KEY_APP_LOG_ENABLE
        log_uart_write_line("error: adc-key init failed");
#endif
        return ret;
    }

    g_adc_key_app_status.event_down = ADC_KEY_ID_NONE;
    g_adc_key_app_status.event_up = ADC_KEY_ID_NONE;
    g_adc_key_app_status.state = adc_key_get_state(&s_adc_key_handle);
    g_adc_key_app_status.raw = adc_key_get_raw(&s_adc_key_handle);
    s_last_state = g_adc_key_app_status.state;
    s_log_elapsed_ms = 0U;

    adc_key_app_log_status("init", g_adc_key_app_status.state, g_adc_key_app_status.raw);
    return 0;
}

void adc_key_app_task(uint32_t elapsed_ms)
{
    adc_key_report_t report = adc_key_poll(&s_adc_key_handle);

    g_adc_key_app_status.event_down = report.key_down;
    g_adc_key_app_status.event_up = report.key_up;
    g_adc_key_app_status.state = report.stable_key;
    g_adc_key_app_status.raw = report.raw;

    if(ADC_KEY_ID_NONE != g_adc_key_app_status.event_down) {
        adc_key_app_log_status("down", g_adc_key_app_status.event_down, g_adc_key_app_status.raw);
    }
    if(ADC_KEY_ID_NONE != g_adc_key_app_status.event_up) {
        adc_key_app_log_status("up", g_adc_key_app_status.event_up, g_adc_key_app_status.raw);
    }

    if(g_adc_key_app_status.state != s_last_state) {
        adc_key_app_log_status("state", g_adc_key_app_status.state, g_adc_key_app_status.raw);
        s_last_state = g_adc_key_app_status.state;
    }

    s_log_elapsed_ms += elapsed_ms;
    if(s_log_elapsed_ms >= ADC_KEY_APP_LOG_PERIOD_MS) {
        s_log_elapsed_ms = 0U;
        adc_key_app_log_status("poll", g_adc_key_app_status.state, g_adc_key_app_status.raw);
    }
}

const adc_key_app_status_t *adc_key_app_get_status(void)
{
    return (const adc_key_app_status_t *)&g_adc_key_app_status;
}
