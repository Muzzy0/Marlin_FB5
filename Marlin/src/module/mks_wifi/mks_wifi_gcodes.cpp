/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#include "mks_wifi_gcodes.h"
#ifdef MKS_WIFI
#include "../../module/printcounter.h"
#include "../../libs/duration_t.h"
#include "../../feature/pause.h"

const uint8_t pak[5]={0xA5,0x07,0x00,0x00,0xFC};
const char m997_idle[]="M997 IDLE\n";
const char m997_printing[]="M997 PRINTING\n";
const char m997_pause[]="M997 PAUSE\n";
const char m115_firmware[]="FIRMWARE_NAME:TFT24\n";

void mks_m991(void){
  char tempBuf[100];
  const int8_t target_extruder = GcodeSuite::get_target_extruder_from_command();
  if (target_extruder < 0) return;

  memset(tempBuf,0,100);

  sprintf((char *)tempBuf,"T:%d /%d B:%d /%d T0:%d /%d T1:0 /0 @:0 B@:0\n", 
  (int)Temperature::degHotend(target_extruder),Temperature::degTargetHotend(target_extruder),
  (int)Temperature::degBed(),Temperature::degTargetBed(),
  (int)Temperature::degHotend(target_extruder),Temperature::degTargetHotend(target_extruder));

  mks_wifi_out_add((uint8_t *)tempBuf,strlen(tempBuf));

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

void mks_m105(void){
  char tempBuf[40 + 6*MKS_DEG_CHARS];
  char e_now[MKS_DEG_CHARS], e_target[MKS_DEG_CHARS], bed_now[MKS_DEG_CHARS], bed_target[MKS_DEG_CHARS];
  const int8_t target_extruder = GcodeSuite::get_target_extruder_from_command();
  if (target_extruder < 0) return;

  mks_fmt_deg(e_now, Temperature::degHotend(target_extruder));
  mks_fmt_deg(e_target, Temperature::degTargetHotend(target_extruder));
  mks_fmt_deg(bed_now, Temperature::degBed());
  mks_fmt_deg(bed_target, Temperature::degTargetBed());

  snprintf(tempBuf, sizeof(tempBuf), "T:%s /%s B:%s /%s T0:%s /%s T1:0.0 /0.0 @:0 B@:0\n",
  e_now, e_target, bed_now, bed_target, e_now, e_target);

  mks_wifi_out_add((uint8_t *)tempBuf,strlen(tempBuf));

  SERIAL_ECHOPGM(STR_OK);
  SERIAL_EOL();
}



void mks_m997(void){
  if(CardReader::isPrinting()){
    mks_wifi_out_add((uint8_t *)m997_printing,strlen(m997_printing));
  }else if(CardReader::isPaused()){
    mks_wifi_out_add((uint8_t *)m997_pause,strlen(m997_pause));
  }else{
    mks_wifi_out_add((uint8_t *)m997_idle,strlen(m997_idle));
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

  if(CardReader::isPrinting()){
    sprintf((char *)buffer, "M992 %02d:%02d:%02d\r\n", hours, minutes, seconds);
    mks_wifi_out_add((uint8_t *)buffer,strlen(buffer));
  };
}

void mks_m994(void){
  char buffer[150];
  char filename[101];

  if(CardReader::isPrinting()){
    CardReader::GetSelectedFilename(filename);
    sprintf((char *)buffer, ("M994 %s;%ld\n"), filename, CardReader::GetSelectedFilesize());
    mks_wifi_out_add((uint8_t *)buffer,strlen(buffer));
  }
  
}


void mks_m27(void){

  // if (CardReader::isPrinting()) {
  //   SERIAL_ECHOPGM(STR_SD_PRINTING_BYTE);
  //   SERIAL_ECHO(0);
  //   SERIAL_CHAR('/');
  //   SERIAL_ECHOLN(100);
  
  //   SERIAL_ECHOPGM(STR_OK);
  //   SERIAL_EOL();

  // }
}

/*
Deleting a file, or selecting one by its long name, hands the SD card to FatFs and back.
That closes the file being printed and aborts the print, so both are refused while an SD
print is running or paused. (The original only held back M20.)
*/
static bool mks_sd_print_in_progress(void){
  return CardReader::isPrinting()
      || (CardReader::isFileOpen() && (print_job_timer.isPaused() || (paused_for_filament_change != 0)));
}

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

#endif
