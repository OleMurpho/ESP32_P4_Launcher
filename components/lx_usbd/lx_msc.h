#pragma once
#include "esp_err.h"
#include "sdmmc_cmd.h"
#include <stdbool.h>
esp_err_t lx_msc_prepare(sdmmc_card_t *card);
void lx_msc_release(void);
bool lx_msc_ejected(void);
