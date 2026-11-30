/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#include "debug_to_uart.h"

#ifdef DEBUG_TO_UART

void debug_to_uart(char *fmt,...){

    char buffer[200];
    va_list ParamList;
    char *ptr = (char *)buffer;

    buffer[0] = ';';
    buffer[1] = ' ';
    
    va_start(ParamList, fmt);
    vsnprintf (buffer+2, 199, fmt, ParamList);
    va_end(ParamList);

    //SERIAL_ECHOLN((char *)&buffer);	

    while(*ptr){
      while(MYSERIAL2.availableForWrite()==0){
        safe_delay(10);				
      }
		MYSERIAL2.write(*ptr++);
    }
   

}
#endif
