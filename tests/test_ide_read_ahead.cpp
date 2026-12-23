// Host-side tests of hard-disk reads through the REAL ide.cpp, compiled against
// a mock bridge (tests/firmware_support/ide/).
//
// Every dataslot_read() is a round trip through the Pocket's host processor, so
// a plain READ SECTORS must not issue one per 512-byte sector.
//
// Compile and run with:
//   g++ -std=c++14 -Itests/firmware_support/ide -Isrc/MPUBIOS/drivers/HDD tests/test_ide_read_ahead.cpp -o /tmp/test_ide_read_ahead && /tmp/test_ide_read_ahead

#include <cstdint>
#include <cstdio>
#include <vector>
#include "../src/MPUBIOS/drivers/HDD/ide.cpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static uint32_t reads, read_sectors, fail_at = ~0u;
static std::vector<uint16_t> sent;                // sector data delivered to the Amiga
static std::vector<uint32_t> blocks;              // sectors per data block
static uint8_t command[12];
static uint16_t last_word, reg_word;
static int abort_after = -1;

static uint16_t pattern(uint32_t lba, uint32_t word) { return (uint16_t)(lba * 257 + word * 3 + 1); }

void HPS_EnableIO() {}
void HPS_DisableIO() {}
uint8_t spi8(uint8_t) { return 0; }
void spi32_w(uint32_t) {}
uint16_t spi_w(uint16_t word) {
  if (word != UIO_DMA_SDIO) return 0;
  if (abort_after >= 0 && (int)blocks.size() > abort_after) return 0xE000 | 4;  // the Amiga sent a new command
  return 0xE000 | 5;
}
uint16_t HPS_fpga_spi_fast(uint16_t word) { reg_word = last_word; last_word = word; return 0; }
void HPS_fpga_spi_fast_block_write(const uint16_t *buf, uint32_t length) {
  if ((reg_word & 0xFF) != 0xFF) return;          // task file registers, not data
  blocks.push_back(length / 256);
  sent.insert(sent.end(), buf, buf + length);
}
void HPS_fpga_spi_fast_block_read(uint16_t *buf, uint32_t length, bool) { memcpy(buf, command, length * 2); }

uint32_t dataslot_size(uint16_t) { return 1; }
uint32_t dataslot_size_lba64(uint16_t) { return 100000; }
uint32_t dataslot_read(uint16_t, uint32_t, uint32_t lba, uint32_t length, bool) {
  reads++;
  CHECK(length <= sizeof(sector_buffer));
  read_sectors += length / 512;
  if (lba <= fail_at && fail_at < lba + length / 512) return 1;
  for (uint32_t i = 0; i < length / 2; i++) ((uint16_t *)sector_buffer)[i] = pattern(lba + i / 256, i % 256);
  return 0;
}
uint32_t dataslot_write(uint16_t, uint32_t, uint32_t, uint32_t, bool) { return 0; }

static void issue(uint8_t cmd, uint32_t lba, uint8_t count) {
  reads = read_sectors = 0; sent.clear(); blocks.clear();
  const uint8_t c[12] = { 0, 0, count, (uint8_t)lba, (uint8_t)(lba >> 8), (uint8_t)(lba >> 16), 0, 0,
                          0, 0, (uint8_t)(0xE0 | (lba >> 24)), cmd };
  memcpy(command, c, 12);
  ide_io(0, 4);
}

static void check_data(uint32_t lba, uint32_t count) {
  CHECK(sent.size() == count * 256);
  bool ok = true;
  for (uint32_t i = 0; i < sent.size(); i++) ok &= sent[i] == pattern(lba + i / 256, i % 256);
  CHECK(ok);
}

int main() {
  ide_img_set(0, 1, 0, 63, 16, 0);
  ide_inst[0].base = IDE0_BASE;

  // READ SECTORS: one-sector blocks to the Amiga, but few host requests.
  issue(0x20, 1000, 32);
  check_data(1000, 32);
  CHECK(blocks.size() == 32 && blocks[0] == 1);
  CHECK(reads == 1);
  printf("READ SECTORS, 32 sectors: %u host requests\n", reads);

  // A count of zero means 256 sectors.
  issue(0x20, 5000, 0);
  check_data(5000, 256);
  CHECK(reads == 8);

  // READ MULTIPLE keeps its block size, also when it does not divide the buffer.
  for (uint8_t spb : { 1, 2, 5, 16, 24, 32 }) {
    ide_inst[0].drive[0].spb = spb;
    for (uint8_t count : { 1, 7, 32, 33, 100, 0 }) {
      const uint32_t n = count ? count : 256;
      issue(0xC4, 70000, count);
      check_data(70000, n);
      CHECK(blocks.size() == (n + spb - 1) / spb);
      CHECK(blocks[0] == (n < spb ? n : spb));
      CHECK(read_sectors == n);                   // never past the request
    }
  }

  // A command that is abandoned part-way ends the transfer.
  abort_after = 2;
  issue(0x20, 1000, 32);
  CHECK(blocks.size() == 3);
  abort_after = -1;

  // An unreadable stretch is served as zeros, the rest is unaffected.
  fail_at = 40;
  issue(0x20, 0, 64);
  CHECK(sent.size() == 64 * 256);
  CHECK(sent[0] == pattern(0, 0) && sent[40 * 256] == 0);
  fail_at = ~0u;

  if (!failures) printf("PASS test_ide_read_ahead\n");
  return failures != 0;
}
