#include "gd32f4xx.h"
#include "systick.h"
#include "app/app_demo.h"

int main(void)
{
    systick_config();
    if(0 != app_demo_init()) {
        while(1) {
        }
    }

    while(1) {
        app_demo_task();
 app_demo_task();
        delay_1ms(app_demo_loop_period_ms());
    }
}
