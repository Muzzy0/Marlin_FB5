/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#include "fatfs_shared.h"

volatile FRESULT res;
volatile FATFS FATFS_Obj;
volatile DIR dir;
volatile FILINFO fno;
