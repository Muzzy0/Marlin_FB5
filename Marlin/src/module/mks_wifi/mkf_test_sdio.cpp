/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#include "mks_test_sdio.h"
#include "../../MarlinCore.h"
#include "../../inc/MarlinConfig.h"
#include "../../libs/Segger/log.h"
#include "../../sd/cardreader.h"
#ifdef MKS_WIFI

void mks_test_sdio(void){
    uint8_t data[512];
    CardReader::mount();

    DEBUG("Start sdio test");
    
    for(uint32_t i=0; i<100000; i++){
        if((i%1000) == 0){
            DEBUG("Progress %d blocks",i);
        }
        SDIO_ReadBlock(i,data);
    }
    
    DEBUG("Finish sdio test");

}


#endif
