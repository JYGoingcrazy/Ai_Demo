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
#ifndef APP_ENABLE_ADC_KEY
#define APP_ENABLE_ADC_KEY APP_ENABLE_BIZ_A
#endif

#ifndef APP_ENABLE_OLED
#define APP_ENABLE_OLED APP_ENABLE_BIZ_A
#endif

#ifndef APP_ENABLE_LOG
#define APP_ENABLE_LOG APP_ENABLE_BIZ_A
#endif

/* OLED boot behavior. */
#ifndef APP_OLED_FILL_WHITE_ON_BOOT
#define APP_OLED_FILL_WHITE_ON_BOOT 1U
#endif

#endif /* APP_CONFIG_H */
