// Host-side tests of hard-disk writes through the REAL ide.cpp, compiled
// against a mock bridge (tests/firmware_support/ide/).
//
// Every dataslot_write() is a round trip through the Pocket's host processor,
// so a plain WRITE SECTORS must batch contiguous sectors into sector_buffer
// instead of issuing one host request per 512-byte sector.

#include <cstdint>
#include <cstdio>
#include <vector>
#include "../src/MPUBIOS/drivers/HDD/ide.cpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static uint32_t writes, written_sectors;
static std::vector<uint16_t> disk;                // simulated disk words
static uint32_t disk_base_lba;
static uint8_t command[12];
static uint32_t recv_lba;
static uint32_t recv_blocks;
static uint16_t last_word, reg_word;
static int abort_after = -1;

static uint16_t pattern(uint32_t lba, uint32_t word) { return (uint16_t)(lba * 313 + word * 7 + 5); }

void HPS_EnableIO() {}
void HPS_DisableIO() {}
uint8_t spi8(uint8_t) { return 0; }
void spi32_w(uint32_t) {}
uint16_t spi_w(uint16_t word) {
  if (word != UIO_DMA_SDIO) return 0;
  if (abort_after >= 0 && (int)recv_blocks >= abort_after) return 0xE000 | 4;  // host aborted
  return 0xE000 | 5;
}
uint16_t HPS_fpga_spi_fast(uint16_t word) { reg_word = last_word; last_word = word; return 0; }
void HPS_fpga_spi_fast_block_write(const uint16_t *, uint32_t) {}
void HPS_fpga_spi_fast_block_read(uint16_t *buf, uint32_t length, bool) {
  if ((reg_word & 0xFF) != 0xFF) {                // task file registers
    memcpy(buf, command, length * 2);
    return;
  }
  const uint32_t secs = length / 256;
  for (uint32_t s = 0; s < secs; s++) {
    for (uint32_t w = 0; w < 256; w++) {
      buf[s * 256 + w] = pattern(recv_lba + s, w);
    }
  }
  recv_lba += secs;
  recv_blocks++;
}

uint32_t dataslot_size(uint16_t) { return 1; }
uint32_t dataslot_size_lba64(uint16_t) { return 100000; }
uint32_t dataslot_read(uint16_t, uint32_t, uint32_t, uint32_t, bool) { return 0; }
uint32_t dataslot_write(uint16_t, uint32_t address, uint32_t lba, uint32_t length, bool) {
  writes++;
  CHECK(address == (uint32_t)(uintptr_t)&sector_buffer);
  CHECK(length > 0 && length <= sizeof(sector_buffer) && (length % 512) == 0);
  const uint32_t secs = length / 512;
  written_sectors += secs;
  if (lba >= disk_base_lba && (lba - disk_base_lba + secs) * 256 <= disk.size()) {
    memcpy(&disk[(lba - disk_base_lba) * 256], sector_buffer, length);
  }
  return 0;
}

static void issue_write(uint8_t cmd, uint32_t lba, uint8_t count) {
  const uint32_t n = count ? count : 256;
  writes = written_sectors = recv_blocks = 0;
  disk_base_lba = lba;
  recv_lba = lba;
  disk.assign(n * 256, 0xBEEF);
  const uint8_t c[12] = { 0, 0, count, (uint8_t)lba, (uint8_t)(lba >> 8), (uint8_t)(lba >> 16), 0, 0,
                          0, 0, (uint8_t)(0xE0 | (lba >> 24)), cmd };
  memcpy(command, c, 12);
  ide_io(0, 4);
}

static void check_disk(uint32_t lba, uint32_t count) {
  bool ok = true;
  for (uint32_t s = 0; s < count; s++) {
    for (uint32_t w = 0; w < 256; w++) ok &= disk[s * 256 + w] == pattern(lba + s, w);
  }
  CHECK(ok);
}

int main() {
  ide_img_set(0, 1, 0, 63, 16, 0);
  ide_inst[0].base = IDE0_BASE;

  // WRITE SECTORS: 32 sectors should flush in 1 host request, not 32.
  issue_write(0x30, 1000, 32);
  check_disk(1000, 32);
  CHECK(written_sectors == 32);
  CHECK(writes == 1);
  printf("WRITE SECTORS, 32 sectors: %u host requests\n", writes);

  // A count of zero means 256 sectors: 8 host requests of 32 sectors each.
  issue_write(0x30, 5000, 0);
  check_disk(5000, 256);
  CHECK(written_sectors == 256);
  CHECK(writes == 8);
  printf("WRITE SECTORS, 256 sectors: %u host requests\n", writes);

  // WRITE MULTIPLE keeps exact data across block sizes that do not divide 32.
  for (uint8_t spb : { 1, 2, 5, 16, 24, 32 }) {
    ide_inst[0].drive[0].spb = spb;
    for (uint8_t count : { 1, 7, 32, 33, 100, 0 }) {
      const uint32_t n = count ? count : 256;
      issue_write(0xC5, 70000, count);
      check_disk(70000, n);
      CHECK(written_sectors == n);
      uint32_t rem = n, buf = 0, expected_writes = 0;
      while (rem) {
        uint32_t c = rem < spb ? rem : spb;
        if (buf && buf + c > ide_io_max_size) { expected_writes++; buf = 0; }
        buf += c; rem -= c;
      }
      if (buf) expected_writes++;
      CHECK(writes == expected_writes);
    }
  }

  // An aborted command mid-transfer flushes already-received sectors.
  abort_after = 3;
  issue_write(0x30, 2000, 32);
  abort_after = -1;
  CHECK(written_sectors == 3 && writes == 1);
  check_disk(2000, 3);

  // Writes before drive->offset do not trigger host writes or corrupt later sectors.
  ide_inst[0].drive[0].offset = 10;
  issue_write(0x30, 8, 8);
  ide_inst[0].drive[0].offset = 0;
  CHECK(written_sectors == 6 && writes == 1);
  for (uint32_t w = 0; w < 2 * 256; w++) CHECK(disk[w] == 0xBEEF);
  for (uint32_t s = 2; s < 8; s++) {
    for (uint32_t w = 0; w < 256; w++) CHECK(disk[s * 256 + w] == pattern(8 + s, w));
  }

  if (!failures) printf("PASS test_ide_write_batch\n");
  return failures != 0;
}
