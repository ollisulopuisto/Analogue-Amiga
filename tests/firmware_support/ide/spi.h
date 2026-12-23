// Host-side stub of src/MPUBIOS/drivers/hps/spi.h for the IDE tests.
#ifndef MOCK_IDE_SPI_H
#define MOCK_IDE_SPI_H
#include <stdint.h>
#define UIO_DMA_WRITE 0x61
#define UIO_DMA_READ  0x62
#define UIO_DMA_SDIO  0x63
void HPS_EnableIO();
void HPS_DisableIO();
uint8_t spi8(uint8_t parm);
uint16_t spi_w(uint16_t word);
void spi32_w(uint32_t parm);
uint16_t HPS_fpga_spi_fast(uint16_t word);
void HPS_fpga_spi_fast_block_write(const uint16_t *buf, uint32_t length);
void HPS_fpga_spi_fast_block_read(uint16_t *buf, uint32_t length, bool printtxt);
#endif
