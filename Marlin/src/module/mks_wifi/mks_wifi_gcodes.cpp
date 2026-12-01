/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#include "mks_wifi_gcodes.h"
#ifdef MKS_WIFI
#include "../../module/printcounter.h"
#include "../../libs/duration_t.h"
#include "../../lcd/marlinui.h"
#include "../../feature/pause.h"

const uint8_t pak[5]={0xA5,0x07,0x00,0x00,0xFC};
const char m115_firmware[]="FIRMWARE_NAME:TFT24\n";

/*
Is a print job under way? Marlin's printingIsPaused() can't be used for the "paused" half:
it is also true while a file is merely open (selected with M23, not started). That has to
read as idle, or the next M23, M30 or upload would be refused.
*/
bool mks_print_running(void){
  // card.isPrinting() also covers an SD print that is being stopped. Until Marlin has
  // finished that abort the card must not be taken away: card.release() would cancel it.
  return Marlin::printingIsActive() || CardReader::isPrinting();
}

bool mks_print_paused(void){
  return print_job_timer.isPaused() || (paused_for_filament_change != 0);
}

bool mks_print_in_progress(void){
  return mks_print_running() || mks_print_paused();
}

/*
An SD print is running, being stopped, or paused: the cases where handing the card to FatFs
would kill a print. Narrower than the above on purpose: a job timer left running by a manual
M109 or M190 is "in progress" for Marlin, but there is no print to protect.
*/
bool mks_sd_print_in_progress(void){
  return CardReader::isPrinting() || (CardReader::isFileOpen() && mks_print_paused());
}

// Long name of the file being printed. Looked up once per file: the lookup reads the directory.
static char mks_printed_name[101];
static uint32_t mks_printed_name_size = 0;  // size of the file the name belongs to, 0 = not looked up

// The temperature line the module reads for its own status (whole degrees)
static void mks_send_temps(const uint8_t e){
  char tempBuf[100];

  snprintf(tempBuf, sizeof(tempBuf), "T:%d /%d B:%d /%d T0:%d /%d T1:0 /0 @:0 B@:0",
  (int)Temperature::degHotend(e),(int)Temperature::degTargetHotend(e),
  (int)Temperature::degBed(),(int)Temperature::degTargetBed(),
  (int)Temperature::degHotend(e),(int)Temperature::degTargetHotend(e));

  mks_wifi_send_line(tempBuf);
}

void mks_m991(void){
  const int8_t target_extruder = GcodeSuite::get_target_extruder_from_command();
  if (target_extruder < 0) return;

  mks_send_temps(target_extruder);

  SERIAL_ECHOPGM(STR_OK);
  SERIAL_EOL();
}

/*
A temperature with one decimal place, as "%.1f" would print it. The firmware is linked with
newlib-nano's integer-only printf, where "%.1f" prints nothing, so the original sent
"T: / B: / ..." with no numbers.
*/
#define MKS_DEG_CHARS 12

static void mks_fmt_deg(char * const out, const float deg){
  long tenths = lroundf(deg * 10.0f);
  const char * const sign = (tenths < 0) ? "-" : "";
  if (tenths < 0) tenths = -tenths;
  if (tenths > 99999) tenths = 99999; // 9999.9: whatever a broken sensor reads, the text fits
  snprintf(out, MKS_DEG_CHARS, "%s%ld.%ld", sign, tenths / 10, tenths % 10);
}

// The temperature line Cura gets for M105 (one decimal place)
static void mks_send_temps_dec(const uint8_t e){
  char tempBuf[40 + 6*MKS_DEG_CHARS];
  char e_now[MKS_DEG_CHARS], e_target[MKS_DEG_CHARS], bed_now[MKS_DEG_CHARS], bed_target[MKS_DEG_CHARS];

  mks_fmt_deg(e_now, Temperature::degHotend(e));
  mks_fmt_deg(e_target, Temperature::degTargetHotend(e));
  mks_fmt_deg(bed_now, Temperature::degBed());
  mks_fmt_deg(bed_target, Temperature::degTargetBed());

  snprintf(tempBuf, sizeof(tempBuf), "T:%s /%s B:%s /%s T0:%s /%s T1:0.0 /0.0 @:0 B@:0",
  e_now, e_target, bed_now, bed_target, e_now, e_target);

  mks_wifi_send_line(tempBuf);
}

void mks_m105(void){
  const int8_t target_extruder = GcodeSuite::get_target_extruder_from_command();
  if (target_extruder < 0) return;

  mks_send_temps_dec(target_extruder);

  SERIAL_ECHOPGM(STR_OK);
  SERIAL_EOL();
}



void mks_m997(void){
  if(mks_print_running()){
    mks_wifi_send_line("M997 PRINTING");
  }else if(mks_print_paused()){
    mks_wifi_send_line("M997 PAUSE");
  }else{
    mks_printed_name_size = 0;
    mks_wifi_send_line("M997 IDLE");
  }
}


void mks_m115(void){
  mks_wifi_out_add((uint8_t *)m115_firmware,strlen(m115_firmware));
}


void mks_m992(void){
  char buffer[30];
  uint32_t duration_sec = print_job_timer.duration();
  uint16_t hours = duration_sec / 3600;
  uint16_t minutes = (duration_sec - hours*3600) / 60;
  uint16_t seconds = (duration_sec - hours*3600 - minutes*60);

  if(mks_print_in_progress()){
    sprintf((char *)buffer, "M992 %02d:%02d:%02d", hours, minutes, seconds);
    mks_wifi_send_line(buffer);
  };
}

void mks_m994(void){
  char buffer[150];

  if(!mks_print_in_progress() || !CardReader::isFileOpen()) return;

  const uint32_t size = CardReader::GetSelectedFilesize();
  if(mks_printed_name_size != size){
    CardReader::GetSelectedFilename(mks_printed_name);
    mks_printed_name_size = size;
  }

  // "1:/" as MKS's own firmware sends it: Cura only shows a job name that has a '/' in it
  snprintf(buffer, sizeof(buffer), "M994 1:/%s;%lu", mks_printed_name, (unsigned long)size);
  mks_wifi_send_line(buffer);
}


// Progress in percent, the number the screen shows (it follows M73 when the slicer sends it)
void mks_m27(void){
  char buffer[16];
  const int percent = mks_print_in_progress() ? (int)TERN(HAS_PRINT_PROGRESS, ui.get_progress_percent(), CardReader::percentDone()) : 0;

  sprintf(buffer, "M27 %d", percent);
  mks_wifi_send_line(buffer);
}

/*
M26 from the module means "stop the print" (in Marlin a bare M26 does nothing: it sets the
SD position and needs S). Stop the way the Stop button on the screen does.
*/
void mks_m26(void){
  if(mks_print_in_progress()){
    TERN(HAS_DISPLAY, ui.abort_print(), card.abortFilePrintSoon());
    mks_wifi_drop_pending(); //What was still waiting for the queue belonged to the print
  }
  mks_wifi_send_line("ok");
}

/*
Deleting a file, or selecting one by its long name, hands the SD card to FatFs and back.
That closes the file being printed and aborts the print, so both are refused while an SD
print is running or paused. (The original only held back M20.)
*/

void mks_m30(char *filename){

  if( (filename[0] == '1') && (filename[1]=':') ){ //Full path form Cura "1:/filename"
    filename[0]='0';
  }

  if(mks_sd_print_in_progress()){
    DEBUG("Printing, M30 refused: %s",filename);
  }else{
    DEBUG("M30: %s",filename);
    sd_delete_file(filename);
  }

  SERIAL_ECHOPGM(STR_OK);
  SERIAL_EOL();

}

void mks_m23(char *filename){
    char dosfilename[14];
    uint8_t dot_pos;

    DEBUG("M23: %s",filename);

    if(mks_sd_print_in_progress()){
      DEBUG("Printing, M23 refused");
      SERIAL_ECHOPGM(STR_OK);
      SERIAL_EOL();
      return;
    }

    if(filename[0] == '/'){
      DEBUG("Strip slash");
      for(uint32_t i = 0; i < strlen(filename) ; i++){
        filename[i] = filename[i+1];
      }
      DEBUG("Fixed name: %s",filename);
    }

    //Имя файла может быть меньше 12 символов, но с расширением .gcode
    //С конца имени файла шагаем к началу, считаем сколько символов до точки
    dot_pos=0;
    for (char *fn = (filename+strlen(filename) - 1); fn > filename; --fn){
      dot_pos++;  
      if (*fn == '.') break;
    }
   
    if((strlen(filename) > 12) || (dot_pos > 4)){
      DEBUG("Long file name");
      if(get_dos_filename(filename,dosfilename)){
        strlcpy(CardReader::longFilename,filename,sizeof(CardReader::longFilename)); //Для отображения на экране
        DEBUG("DOS file name: %s",dosfilename);
        card.openFileRead(dosfilename);
    }else{
      ERROR("Can't find dos file name");
    }

    }else{
      DEBUG("DOS file name");
      card.openFileRead(filename);
    }

  SERIAL_ECHOPGM(STR_OK);
  SERIAL_EOL();

}

/*
The module's status and stop commands, answered as soon as their packet arrives instead of
going through the G-code queue. The module polls with several of them in one packet every
5 seconds, and while an SD print keeps the queue full only the first line of a packet got in:
M997 never did, so the module (and Cura) never learned that the printer was printing.

Returns true if the line was one of them. The caller then doesn't queue it.
M26, M27 and M105 are only taken without parameters; with them they keep their Marlin meaning.
stop_allowed is false when the line came in the same packet as status poll commands: a Stop
never does, so an "M26" there is the poll's "M27" with one bit flipped.
*/
bool mks_wifi_fast_command(const char * const line, const bool stop_allowed){
  const char *p = line;

  while(*p == ' ') p++;

  if((*p == 'N') || (*p == 'n')){ //Line number
    p++;
    while((*p >= '0') && (*p <= '9')) p++;
    while(*p == ' ') p++;
  }

  if((*p != 'M') && (*p != 'm')) return false;
  p++;

  if((*p < '0') || (*p > '9')) return false;

  uint32_t code = 0;
  while((*p >= '0') && (*p <= '9')){
    code = code * 10 + (*p - '0');
    if(code > 9999) return false;
    p++;
  }

  if(*p == '.') return false; //Subcode

  while(*p == ' ') p++;
  const bool no_params = (*p == 0) || (*p == 0x0d) || (*p == '*') || (*p == ';');

  switch(code){
    case 997: mks_m997(); return true;
    case 991: mks_send_temps(0); return true;
    case 992: mks_m992(); return true;
    case 994: mks_m994(); return true;

    case 105:
      if(!no_params) return false;
      mks_send_temps_dec(0);
      mks_wifi_send_line("ok");
      return true;

    case 27:
      if(!no_params) return false;
      mks_m27();
      return true;

    case 26:
      if(!no_params) return false;
      if(stop_allowed) mks_m26(); //Otherwise it is a damaged status poll: neither stop nor queue it
      return true;

    default:
      return false;
  }
}

#endif
