#ifndef ADC_KEY_APP_H
#define ADC_KEY_APP_H

#include "adc_key.h"
#include <stdint.h>

/* ===== Application-level default config (override by editing this file) ===== */
#ifndef ADC_KEY_APP_ADC_PERIPH
#define ADC_KEY_APP_ADC_PERIPH ADC0
#endif

#ifndef ADC_KEY_APP_ADC_RCU
#define ADC_KEY_APP_ADC_RCU RCU_ADC0
#endif

#ifndef ADC_KEY_APP_GPIO_PORT
#define ADC_KEY_APP_GPIO_PORT GPIOA
#endif

#ifndef ADC_KEY_APP_GPIO_RCU
#define ADC_KEY_APP_GPIO_RCU RCU_GPIOA
#endif

#ifndef ADC_KEY_APP_GPIO_PIN
#define ADC_KEY_APP_GPIO_PIN GPIO_PIN_0
#endif

#ifndef ADC_KEY_APP_ADC_CHANNEL
#define ADC_KEY_APP_ADC_CHANNEL ADC_CHANNEL_0
#endif

#ifndef ADC_KEY_APP_SAMPLE_TIME
#define ADC_KEY_APP_SAMPLE_TIME ADC_SAMPLETIME_480
#endif

#ifndef ADC_KEY_APP_ADC_CLOCK
#define ADC_KEY_APP_ADC_CLOCK ADC_ADCCK_PCLK2_DIV8
#endif

#ifndef ADC_KEY_APP_BORDER_SW1_SW2
#define ADC_KEY_APP_BORDER_SW1_SW2 1241U
#endif

#ifndef ADC_KEY_APP_BORDER_SW2_SW3
#define ADC_KEY_APP_BORDER_SW2_SW3 1954U
#endif

#ifndef ADC_KEY_APP_BORDER_SW3_RELEASE
#define ADC_KEY_APP_BORDER_SW3_RELEASE 2501U
#endif

#ifndef ADC_KEY_APP_AVG_SAMPLES
#define ADC_KEY_APP_AVG_SAMPLES 8U
#endif

#ifndef ADC_KEY_APP_DEBOUNCE_COUNT
#define ADC_KEY_APP_DEBOUNCE_COUNT 4U
#endif

#ifndef ADC_KEY_APP_ADC_TIMEOUT
#define ADC_KEY_APP_ADC_TIMEOUT 0x1FFFFU
#endif

#ifndef ADC_KEY_APP_LOG_ENABLE
#define ADC_KEY_APP_LOG_ENABLE 0U
#endif

#ifndef ADC_KEY_APP_LOG_BAUDRATE
#define ADC_KEY_APP_LOG_BAUDRATE 115200U
#endif

#ifndef ADC_KEY_APP_LOG_PERIOD_MS
#define ADC_KEY_APP_LOG_PERIOD_MS 200U
#endif

typedef struct {
    adc_key_id_t event_down;
    adc_key_id_t event_up;
    adc_key_id_t state;
    uint16_t raw;
} adc_key_app_status_t;

extern volatile adc_key_app_status_t g_adc_key_app_status;

int32_t adc_key_app_init(void);
void adc_key_app_task(uint32_t elapsed_ms);
const adc_key_app_status_t *adc_key_app_get_status(void);
const char *adc_key_app_key_name(adc_key_id_t key);

#endif /* ADC_KEY_APP_H */
