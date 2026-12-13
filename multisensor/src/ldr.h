#ifndef LDR_H
#define LDR_H

#include "esp_err.h"
#include <stdbool.h>

esp_err_t ldr_init(void);

bool ldr_is_bright(void);

#endif
