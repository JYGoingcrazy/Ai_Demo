#include "app_demo.h"
#include "app_config.h"
#include "gun_module.h"

int32_t app_demo_init(void)
{
    return gun_module_init();
}

void app_demo_task(void)
{
    gun_module_task(APP_LOOP_PERIOD_MS);
}

uint32_t app_demo_loop_period_ms(void)
{
    return APP_LOOP_PERIOD_MS;
}
