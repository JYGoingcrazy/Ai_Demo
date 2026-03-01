#include "gun_module.h"
#include "app_config.h"

#if APP_ENABLE_GUN_MODULE

#if APP_ENABLE_ADC_KEY
#include "adc_key_app.h"
#endif

#if APP_ENABLE_OLED
#include "oled_i2c.h"
#endif

#if APP_ENABLE_SEG188
#include "seg188_app.h"
#endif

#if APP_ENABLE_TOUCH_KEY
#include "touch_key_app.h"
#endif

#if APP_ENABLE_XL7219
#include "xl7219_app.h"
#endif

#if APP_ENABLE_WS2812
#include "ws2812_app.h"
#endif

#if APP_ENABLE_LOG
#include "log_uart.h"
#endif

typedef enum {
    APP_GUN_STATE_OFF = 0,
    APP_GUN_STATE_RUNNING,
    APP_GUN_STATE_PAUSED
} app_gun_state_t;

typedef struct {
    uint8_t mode;
    uint8_t intensity;
    app_gun_state_t state;
    uint32_t remain_seconds;
    uint32_t run_elapsed_ms;
    uint8_t display_dirty;
} app_gun_control_t;

static app_gun_control_t s_gun = {
    .mode = 1U,
    .intensity = 0U,
    .state = APP_GUN_STATE_OFF,
    .remain_seconds = APP_GUN_SESSION_SECONDS,
    .run_elapsed_ms = 0U,
    .display_dirty = 1U
};

static uint32_t gun_module_str_append(char *buf, uint32_t buf_len, uint32_t idx, const char *str)
{
    if((NULL == buf) || (0U == buf_len) || (NULL == str)) {
        return idx;
    }

    while((*str != '\0') && ((idx + 1U) < buf_len)) {
        buf[idx++] = *str++;
    }
    buf[idx] = '\0';
    return idx;
}

static uint32_t gun_module_u32_append(char *buf, uint32_t buf_len, uint32_t idx, uint32_t value)
{
    char tmp[10];
    uint8_t n = 0U;

    if((NULL == buf) || (0U == buf_len)) {
        return idx;
    }

    if(0U == value) {
        if((idx + 1U) < buf_len) {
            buf[idx++] = '0';
            buf[idx] = '\0';
        }
        return idx;
    }

    while((value > 0U) && (n < (uint8_t)sizeof(tmp))) {
        tmp[n++] = (char)('0' + (value % 10U));
        value /= 10U;
    }

    while((n > 0U) && ((idx + 1U) < buf_len)) {
        n--;
        buf[idx++] = tmp[n];
    }
    buf[idx] = '\0';
    return idx;
}

static void gun_module_reset_session(void)
{
    s_gun.remain_seconds = APP_GUN_SESSION_SECONDS;
    s_gun.run_elapsed_ms = 0U;
}

static const char *gun_module_intensity_name(uint8_t intensity)
{
    switch(intensity) {
    case 0U:
        return "LOW";
    case 1U:
        return "MED";
    case 2U:
        return "HIGH";
    default:
        return "UNK";
    }
}

static const char *gun_module_state_name(app_gun_state_t state)
{
    switch(state) {
    case APP_GUN_STATE_RUNNING:
        return "RUN";
    case APP_GUN_STATE_PAUSED:
        return "PAUSE";
    case APP_GUN_STATE_OFF:
    default:
        return "OFF";
    }
}

#if APP_ENABLE_LOG
static void gun_module_log_snapshot(const char *tag)
{
    log_uart_write_str(tag);
    log_uart_write_str(" mode=");
    log_uart_write_u32(s_gun.mode);
    log_uart_write_str(" level=");
    log_uart_write_str(gun_module_intensity_name(s_gun.intensity));
    log_uart_write_str(" state=");
    log_uart_write_str(gun_module_state_name(s_gun.state));
    log_uart_write_str(" remain=");
    log_uart_write_u32(s_gun.remain_seconds);
    log_uart_write_str("s\r\n");
}
#endif

#if APP_ENABLE_OLED
static void gun_module_oled_build_line_mode(char *buf, uint32_t len)
{
    uint32_t idx = 0U;
    idx = gun_module_str_append(buf, len, idx, "MODE:");
    (void)gun_module_u32_append(buf, len, idx, s_gun.mode);
}

static void gun_module_oled_build_line_intensity(char *buf, uint32_t len)
{
    uint32_t idx = 0U;
    idx = gun_module_str_append(buf, len, idx, "INTENSITY:");
    (void)gun_module_str_append(buf, len, idx, gun_module_intensity_name(s_gun.intensity));
}

static void gun_module_oled_build_line_state(char *buf, uint32_t len)
{
    uint32_t idx = 0U;
    uint32_t minutes;
    uint32_t seconds;

    idx = gun_module_str_append(buf, len, idx, "STATE:");
    idx = gun_module_str_append(buf, len, idx, gun_module_state_name(s_gun.state));

#if (APP_GUN_SESSION_SECONDS > 0U)
    if((APP_GUN_STATE_RUNNING == s_gun.state) || (APP_GUN_STATE_PAUSED == s_gun.state)) {
        minutes = s_gun.remain_seconds / 60U;
        seconds = s_gun.remain_seconds % 60U;

        idx = gun_module_str_append(buf, len, idx, " ");
        idx = gun_module_u32_append(buf, len, idx, minutes);
        idx = gun_module_str_append(buf, len, idx, ":");
        if(seconds < 10U) {
            idx = gun_module_str_append(buf, len, idx, "0");
        }
        (void)gun_module_u32_append(buf, len, idx, seconds);
    }
#else
    (void)minutes;
    (void)seconds;
#endif
}

static int32_t gun_module_oled_refresh(void)
{
    int32_t ret;
    char line0[24];
    char line1[24];
    char line2[24];

    line0[0] = '\0';
    line1[0] = '\0';
    line2[0] = '\0';

    gun_module_oled_build_line_mode(line0, sizeof(line0));
    gun_module_oled_build_line_intensity(line1, sizeof(line1));
    gun_module_oled_build_line_state(line2, sizeof(line2));

    ret = oled_i2c_draw_text_line(0U, line0);
    if(ret != 0) {
        return ret;
    }
    ret = oled_i2c_draw_text_line(2U, line1);
    if(ret != 0) {
        return ret;
    }
    ret = oled_i2c_draw_text_line(4U, line2);
    if(ret != 0) {
        return ret;
    }

    return 0;
}
#endif

#if APP_ENABLE_ADC_KEY
static void gun_module_handle_key(adc_key_id_t key)
{
    uint8_t mode_count = (uint8_t)APP_GUN_MODE_COUNT;
    uint8_t intensity_count = (uint8_t)APP_GUN_INTENSITY_COUNT;

    if(0U == mode_count) {
        mode_count = 1U;
    }
    if((0U == intensity_count) || (intensity_count > 3U)) {
        intensity_count = 3U;
    }

    switch(key) {
    case ADC_KEY_SW1:
        s_gun.mode++;
        if(s_gun.mode > mode_count) {
            s_gun.mode = 1U;
        }
        break;
    case ADC_KEY_SW2:
        s_gun.intensity++;
        if(s_gun.intensity >= intensity_count) {
            s_gun.intensity = 0U;
        }
        break;
    case ADC_KEY_SW3:
        if(APP_GUN_STATE_OFF == s_gun.state) {
            gun_module_reset_session();
            s_gun.state = APP_GUN_STATE_RUNNING;
        } else if(APP_GUN_STATE_RUNNING == s_gun.state) {
            s_gun.state = APP_GUN_STATE_PAUSED;
        } else {
            gun_module_reset_session();
            s_gun.state = APP_GUN_STATE_OFF;
        }
        break;
    default:
        return;
    }

    s_gun.display_dirty = 1U;

#if APP_ENABLE_LOG
    gun_module_log_snapshot("app:key");
#endif
}
#endif

static void gun_module_update_runtime(uint32_t elapsed_ms)
{
#if (APP_GUN_SESSION_SECONDS > 0U)
    if(APP_GUN_STATE_RUNNING == s_gun.state) {
        s_gun.run_elapsed_ms += elapsed_ms;

        while(s_gun.run_elapsed_ms >= 1000U) {
            s_gun.run_elapsed_ms -= 1000U;

            if(s_gun.remain_seconds > 0U) {
                s_gun.remain_seconds--;
                s_gun.display_dirty = 1U;
            }

            if(0U == s_gun.remain_seconds) {
                s_gun.state = APP_GUN_STATE_OFF;
                s_gun.display_dirty = 1U;
#if APP_ENABLE_LOG
                gun_module_log_snapshot("app:timeout");
#endif
                break;
            }
        }
    }
#else
    (void)elapsed_ms;
#endif
}

int32_t gun_module_init(void)
{
    int32_t ret = 0;

#if (APP_ENABLE_LOG && !APP_ENABLE_ADC_KEY)
    log_uart_init(115200U);
    log_uart_write_line("boot: app demo started");
#endif

#if APP_ENABLE_ADC_KEY
    ret = adc_key_app_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: adc_key init failed");
#endif
        return -11;
    }
#endif

#if APP_ENABLE_SEG188
    ret = seg188_app_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: seg188 init failed");
#endif
    }
#endif

#if APP_ENABLE_TOUCH_KEY
    ret = touch_key_app_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: touch init failed");
#endif
    }
#endif

#if APP_ENABLE_XL7219
    ret = xl7219_app_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: xl7219 init failed");
#endif
    }
#endif

#if APP_ENABLE_WS2812
    ret = ws2812_app_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: ws2812 init failed");
#endif
    }
#endif

#if APP_ENABLE_OLED
    ret = oled_i2c_init();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: oled init failed");
#endif
        return -21;
    }
#if APP_ENABLE_LOG
    log_uart_write_line("app: oled init ok");
#endif
#if APP_OLED_FILL_WHITE_ON_BOOT
    ret = oled_i2c_fill(0xFFU);
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: oled fill failed");
#endif
        return -22;
    }
#endif

    ret = oled_i2c_clear();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: oled clear failed");
#endif
        return -23;
    }
#endif

    s_gun.mode = 1U;
    s_gun.intensity = 0U;
    s_gun.state = APP_GUN_STATE_OFF;
    gun_module_reset_session();
    s_gun.display_dirty = 1U;

#if APP_ENABLE_OLED
    ret = gun_module_oled_refresh();
    if(ret != 0) {
#if APP_ENABLE_LOG
        log_uart_write_line("app: oled refresh failed");
#endif
        return -24;
    }
    s_gun.display_dirty = 0U;
#endif

#if APP_ENABLE_LOG
    gun_module_log_snapshot("app:init");
#endif

    return 0;
}

void gun_module_task(uint32_t elapsed_ms)
{
#if APP_ENABLE_ADC_KEY
    const adc_key_app_status_t *key_status;

    adc_key_app_task(elapsed_ms);

    key_status = adc_key_app_get_status();
    if((NULL != key_status) && (ADC_KEY_ID_NONE != key_status->event_down)) {
        gun_module_handle_key(key_status->event_down);
    }
#endif

#if APP_ENABLE_SEG188
    seg188_app_update(elapsed_ms, s_gun.mode, s_gun.intensity, (uint8_t)s_gun.state);
#endif

#if APP_ENABLE_TOUCH_KEY
    touch_key_app_task(elapsed_ms);
#endif

#if APP_ENABLE_XL7219
    xl7219_app_task(elapsed_ms);
#endif

#if APP_ENABLE_WS2812
#if APP_ENABLE_SEG188
    /* Release seg188 scan pins to input before WS2812 bit-bang to prevent
     * the shared DIN line from being driven by seg188 during the write. */
    seg188_app_release();
#endif
    ws2812_app_task(elapsed_ms);
#endif

    gun_module_update_runtime(elapsed_ms);

#if APP_ENABLE_OLED
    if(s_gun.display_dirty != 0U) {
        if(0 == gun_module_oled_refresh()) {
            s_gun.display_dirty = 0U;
        }
    }
#endif
}

#else

int32_t gun_module_init(void)
{
    return 0;
}

void gun_module_task(uint32_t elapsed_ms)
{
    (void)elapsed_ms;
}

#endif /* APP_ENABLE_GUN_MODULE */
