/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#ifndef MKS_WIFI_UI_H
#define MKS_WIFI_UI_H

#include "../../MarlinCore.h"

#if ENABLED(TFT_480x320) || ENABLED(TFT_480x320_SPI)

void mks_update_status(char *filename,uint32_t current_filesize, uint32_t file_size);
void mks_end_transmit(void);
void mks_upload_screen(void);
#endif

#endif