#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Main loop period (ms). */
#ifndef APP_LOOP_PERIOD_MS
#define APP_LOOP_PERIOD_MS 5U
#endif

/* Business package switch (A section). */
#ifndef APP_ENABLE_BIZ_A
#define APP_ENABLE_BIZ_A 1U
#endif

/* Feature switches. */
#ifndef APP_ENABLE_GUN_MODULE
#define APP_ENABLE_GUN_MODULE 1U
#endif

#ifndef APP_ENABLE_ADC_KEY
#define APP_ENABLE_ADC_KEY APP_ENABLE_BIZ_A
#endif

#ifndef APP_ENABLE_OLED
#define APP_ENABLE_OLED APP_ENABLE_BIZ_A
#endif

#ifndef APP_ENABLE_LOG
#define APP_ENABLE_LOG APP_ENABLE_BIZ_A
#endif

#ifndef APP_LOG_HEARTBEAT_ENABLE
#define APP_LOG_HEARTBEAT_ENABLE 0U
#endif

#ifndef APP_ENABLE_SEG188
#define APP_ENABLE_SEG188 APP_ENABLE_BIZ_A
#endif

#ifndef APP_ENABLE_TOUCH_KEY
#define APP_ENABLE_TOUCH_KEY 0U
#endif

#ifndef APP_ENABLE_XL7219
#define APP_ENABLE_XL7219 APP_ENABLE_BIZ_A
#endif

/* If enabled, run a WS2812 reset pulse on boot using ws2812_app pin config. */
#ifndef APP_WS2812_DATA_HOLD_LOW
#define APP_WS2812_DATA_HOLD_LOW 0U
#endif

#ifndef APP_ENABLE_WS2812
#define APP_ENABLE_WS2812 APP_ENABLE_BIZ_A
#endif

/* OLED boot behavior. */
#ifndef APP_OLED_FILL_WHITE_ON_BOOT
#define APP_OLED_FILL_WHITE_ON_BOOT 1U
#endif

/* Massage-gun behavior. */
#ifndef APP_GUN_MODE_COUNT
#define APP_GUN_MODE_COUNT 3U
#endif

#ifndef APP_GUN_INTENSITY_COUNT
#define APP_GUN_INTENSITY_COUNT 3U
#endif

/* Countdown duration shown in RUN/PAUSE states. */
#ifndef APP_GUN_SESSION_SECONDS
#define APP_GUN_SESSION_SECONDS 600U
#endif

#endif /* APP_CONFIG_H */
