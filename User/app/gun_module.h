#ifndef GUN_MODULE_H
#define GUN_MODULE_H

#include <stdint.h>

int32_t gun_module_init(void);
void gun_module_task(uint32_t elapsed_ms);

#endif /* GUN_MODULE_H */
