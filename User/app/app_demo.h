#ifndef APP_DEMO_H
#define APP_DEMO_H

#include <stdint.h>

int32_t app_demo_init(void);
void app_demo_task(void);
uint32_t app_demo_loop_period_ms(void);

#endif /* APP_DEMO_H */
