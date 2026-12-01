/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#ifndef MKS_WIFI_GCODES_H
#define MKS_WIFI_GCODES_H

#include "../../gcode/gcode.h"
#include "../temperature.h"
#include "../../sd/cardreader.h"
#include "mks_wifi.h"
#include "mks_wifi_sd.h"

#ifdef MKS_WIFI

void mks_m991(void);
void mks_m992(void);
void mks_m994(void);
void mks_m997(void);
void mks_m115(void);
void mks_m105(void);
void mks_m23(char *filename);
void mks_m26(void);
void mks_m27(void);
void mks_m30(char *filename);

// A print job is running / paused / either. A file that is only selected doesn't count.
bool mks_print_running(void);
bool mks_print_paused(void);
bool mks_print_in_progress(void);
// An SD print is running, being stopped or paused (the card must not be taken away)
bool mks_sd_print_in_progress(void);

// Answer one of the module's own commands at once. True if the line was one (don't queue it).
// stop_allowed: false if the line shares its packet with status poll commands.
bool mks_wifi_fast_command(const char * const line, const bool stop_allowed);

#endif

#endif