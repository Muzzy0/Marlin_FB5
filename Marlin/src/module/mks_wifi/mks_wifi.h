/**
 * Flying Bear MKS WiFi support, ported from Sergey1560/Marlin_FB4S (branch FB4S_WIFI)
 * <https://github.com/Sergey1560/Marlin_FB4S> by Sergey1560 and contributors.
 * Part of this Marlin fork, distributed under the GPL-3.0 (see LICENSE).
 */
#ifndef MKS_WIFI_H
#define MKS_WIFI_H
#include "../../MarlinCore.h"
#include "../../inc/MarlinConfig.h"
#include "../../libs/Segger/log.h"
#include "mks_wifi_settings.h"
#include "../../gcode/queue.h"

void mks_wifi_out_add(uint8_t *data, uint32_t size);

#ifdef MKS_WIFI

#ifndef MKS_WIFI_SERIAL_NUM
  #error "MKS_WIFI needs the MKS WiFi pins of a Flying Bear Robin Nano pin file (MKS_WIFI_SERIAL_NUM)"
#endif

// True while the command being processed arrived on the WiFi port (set in GcodeSuite::process_next_command)
extern bool mks_cmd_from_wifi;

// The WiFi port is recognised by its index in the serial port list (queue, serial_hook.h),
// which is 1 for SERIAL_PORT_2, and compared with this hardware port number.
static_assert(MKS_WIFI_SERIAL_NUM == 1, "MKS_WIFI needs the WiFi module on SERIAL_PORT_2 1");
static_assert(NUM_SERIAL >= 2, "MKS_WIFI needs SERIAL_PORT_2 to be enabled");

#define MKS_OUT_BUFF_SIZE (ESP_PACKET_DATA_MAX_SIZE)
#define MKS_IN_BUFF_SIZE (ESP_PACKET_DATA_MAX_SIZE + 30)

#define MKS_TOTAL_PACKET_SIZE (ESP_PACKET_DATA_MAX_SIZE+10)
#define WIFI_MODE_STA				(uint8_t)2
#define WIFI_MODE_AP				(uint8_t)1

typedef struct
{
	uint8_t type; 
	uint16_t dataLen;
	uint8_t *data; 
} ESP_PROTOC_FRAME;

#define ESP_PROTOC_HEAD				(uint8_t)0xa5
#define ESP_PROTOC_TAIL				(uint8_t)0xfc

#define ESP_TYPE_NET				(uint8_t)0x0
#define ESP_TYPE_GCODE				(uint8_t)0x1
#define ESP_TYPE_FILE_FIRST			(uint8_t)0x2
#define ESP_TYPE_FILE_FRAGMENT		(uint8_t)0x3
#define ESP_TYPE_WIFI_LIST		    (uint8_t)0x4

#define ESP_PACKET_DATA_MAX_SIZE	1024
#define ESP_SERIAL_OUT_MAX_SIZE		1024

#define ESP_NET_WIFI_CONNECTED		(uint8_t)0x0A
#define ESP_NET_WIFI_EXCEPTION		(uint8_t)0x0E

#define NOP	__asm volatile ("nop")


void mks_wifi_init(void);

void mks_wifi_set_param(void);

uint8_t mks_wifi_input(uint8_t data);

// Read what the module has sent (every main loop pass, also while the G-code queue is full)
void mks_wifi_poll(void);

// Forget the lines from the module that are still waiting for room in the G-code queue
void mks_wifi_drop_pending(void);
void mks_wifi_parse_packet(ESP_PROTOC_FRAME *packet);

uint16_t mks_wifi_build_packet(uint8_t *packet, ESP_PROTOC_FRAME *esp_frame);

uint8_t mks_wifi_check_packet(uint8_t *in_data);
uint8_t check_char_allowed(char data);

void mks_wifi_send(uint8_t *packet, uint16_t size);

// Send one complete line (no line break in it) to the module now, as a packet of its own
void mks_wifi_send_line(const char * const line);

#endif
#endif