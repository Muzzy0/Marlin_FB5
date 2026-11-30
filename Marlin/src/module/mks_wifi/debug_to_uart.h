/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#ifndef DEBUG_UART_H
#define DEBUG_UART_H

#include "../../MarlinCore.h"
#include "../../inc/MarlinConfig.h"

#ifdef DEBUG_TO_UART

void debug_to_uart(char *fmt,...);

#endif

#endif