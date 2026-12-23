// Host-side stub of src/MPUBIOS/drivers/apf/apf.h for the IDE tests.
#ifndef MOCK_IDE_APF_H
#define MOCK_IDE_APF_H
#include <stdint.h>
uint32_t dataslot_size(uint16_t dataslot);
uint32_t dataslot_size_lba64(uint16_t dataslot);
uint32_t dataslot_read(uint16_t dataslot, uint32_t address, uint32_t offset, uint32_t length, bool lba48 = false);
uint32_t dataslot_write(uint16_t dataslot, uint32_t address, uint32_t offset, uint32_t length, bool lba48 = false);
#endif
