/**
 * MKS Robin Nano: settings in the board's W25Q64BV SPI flash (U5).
 *
 * The 4 KB of settings are kept in RAM while Marlin reads and writes them one byte at a time;
 * when the settings store is closed (PersistentStore::access_finish) the sector is erased and
 * rewritten, but only if something changed. SPI_EEPROM_OFFSET is where the sector starts.
 *
 * Ported from Sergey1560/Marlin_FB4S (the "only if something changed" part is new:
 * the original rewrote the sector every time the settings were read, e.g. at every boot).
 */
#include "../../inc/MarlinConfig.h"

#if ENABLED(SPI_EEPROM_W25Q)

#include "../../libs/W25Qxx.h"
#include "../../libs/Segger/log.h"
#include "eeprom_if.h"

// The settings live in a single flash sector, at a fixed place, for compatibility with the original firmware
static_assert(SPI_EEPROM_OFFSET == 0x700000 && MARLIN_EEPROM_SIZE == 4096, "W25Q settings layout must stay at 0x700000, 4096 bytes");

static uint8_t spi_eeprom[MARLIN_EEPROM_SIZE];
static bool spi_eeprom_dirty = false;

void eeprom_init() {
  DEBUG("Start EEPROM");
  W25QXX.init(SPI_EIGHTH_SPEED);
  W25QXX.SPI_FLASH_BufferRead(spi_eeprom, SPI_EEPROM_OFFSET, MARLIN_EEPROM_SIZE);
  spi_eeprom_dirty = false;
}

void eeprom_hw_deinit() {
  if (!spi_eeprom_dirty) return;
  DEBUG("Finish EEPROM");
  W25QXX.SPI_FLASH_WriteEnable();
  W25QXX.SPI_FLASH_SectorErase(SPI_EEPROM_OFFSET);
  W25QXX.SPI_FLASH_BufferWrite(spi_eeprom, SPI_EEPROM_OFFSET, MARLIN_EEPROM_SIZE);
  spi_eeprom_dirty = false;
}

void eeprom_write_byte(uint8_t *pos, uint8_t value) {
  const unsigned addr = (unsigned)pos;
  if (addr < MARLIN_EEPROM_SIZE) {
    if (spi_eeprom[addr] != value) { spi_eeprom[addr] = value; spi_eeprom_dirty = true; }
  }
  else
    ERROR("Write out of SPI size: %u %u", addr, (unsigned)MARLIN_EEPROM_SIZE);
}

uint8_t eeprom_read_byte(uint8_t *pos) {
  const unsigned addr = (unsigned)pos;
  if (addr < MARLIN_EEPROM_SIZE) return spi_eeprom[addr];
  ERROR("Read out of SPI size: %u %u", addr, (unsigned)MARLIN_EEPROM_SIZE);
  return 0;
}

#endif // SPI_EEPROM_W25Q
