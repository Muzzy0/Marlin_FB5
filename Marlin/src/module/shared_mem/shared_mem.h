/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#include <stdio.h>
#include "../../MarlinCore.h"
#include "../../inc/MarlinConfig.h"

#ifdef STM32F1
#define SHARED_MEM_1KB_COUNT    8
#define SHARED_MEM_SIZE         SHARED_MEM_1KB_COUNT*1024
#endif

#ifdef STM32F4
#define SHARED_MEM_1KB_COUNT    16
#define SHARED_MEM_SIZE         SHARED_MEM_1KB_COUNT*1024
#endif

extern volatile uint8_t shared_mem[SHARED_MEM_SIZE];

#endif