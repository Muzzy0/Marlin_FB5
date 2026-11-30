/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#ifndef FAT_FS_SHARED_H
#define FAT_FS_SHARED_H

#include "ff.h"

extern volatile FRESULT res;
extern volatile FATFS FATFS_Obj;
extern volatile DIR dir;
extern volatile FILINFO fno;


#endif