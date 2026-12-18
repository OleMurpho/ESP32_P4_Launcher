#pragma once
#include "esp_err.h"
#include "sdmmc_cmd.h"
#include <stdbool.h>
esp_err_t lx_msc_prepare(sdmmc_card_t *card);
void lx_msc_release(void);
bool lx_msc_ejected(void);

/* components/fatfs/diskio/diskio_sdmmc.c: the card's sectors with the launcher's recovery */
esp_err_t ff_sdmmc_card_read(sdmmc_card_t *card, void *buf, size_t sector, size_t count);
esp_err_t ff_sdmmc_card_write(sdmmc_card_t *card, const void *buf, size_t sector, size_t count);
