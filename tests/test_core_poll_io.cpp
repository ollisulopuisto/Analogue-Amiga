// Host-side test of the REAL core_poll_io() from src/MPUBIOS/app/core.cpp.
//
// The status poll must read at least two words inside one FPGA select, although
// the words after the first look unused: src/fpga/core/amiga/paula_floppy.v
// starts a disk DMA only on the second word of a poll (DISKDMA_IDLE: cmd_fdd &&
// stb7 && cmd_cnt==1), and deselecting resets cmd_cnt. Commit 24c3086 removed
// the "vestigial" reads, and no floppy loaded in any release until they were
// put back. The firmware source itself is compiled here, so removing them again
// fails this test.

#include <cstdint>
#include <cstdio>

#define CORE_H  // core.cpp's own core.h pulls in the hardware; the mocks below replace it

enum { UIO_MM2_RST, DATASLOT_BIOS_BASE = 210, DATASLOT_HDD_BASE = 310, DATASLOT_FDD_BASE = 320 };
enum { CMD_RDTRK = 0x01, CMD_WRTRK = 0x02, DSK_INSERTED = 0x01 };

static uint32_t regs[32];
#define AFP_REGISTOR(n) regs[n]
#define CORE_OUTPUT_REGISTOR() regs[16]
#define DATASLOT_UPDATE_REG(n) regs[17 + (n)]
#define mainprintf(...) ((void)0)

struct { unsigned char status; } df[4];

static bool selected;
static int words, selects, handled, noted;
static uint16_t status_word;
static unsigned char got_c1, got_c2;

void HPS_EnableFpga() { selected = true; selects++; words = 0; }
void HPS_DisableFpga() { selected = false; }
uint16_t spi_w(uint16_t) { return selected && words++ == 0 ? status_word : 0xFFFF; }
void HandleFDD(unsigned char c1, unsigned char c2) { handled++; got_c1 = c1; got_c2 = c2; }
void minimig_fdd_read_note(uint8_t drive) { if (drive == 0) noted++; }
uint16_t ide_check() { return 0; }
void ide_io(int, int) {}
void HPS_spi_uio_cmd8(int, int) {}
void riscusleep(int) {}
void dataslot_cache_invalidate() {}
void minimig_restart_first() {}
void minimig_restart_running_core() {}
void minimig_fdd_update() {}
void minimig_hdd_update() {}
void input_setup() {}
void input_update() {}
void core_update_dataslots();

#include "../src/MPUBIOS/app/core.cpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static void poll(uint16_t word) {
  status_word = word;
  selects = handled = noted = 0;
  core_poll_io();
  CHECK(selects == 1 && !selected);
  CHECK(words == 3);  // two are the minimum the FPGA needs; three is what upstream sends
  CHECK(handled == 1 && got_c1 == (word >> 8) && got_c2 == (word & 0xFF));  // the first word is the status
}

int main() {
  poll(0x0000);
  CHECK(noted == 0);
  poll(0x1234);

  // A track request counts as "the Amiga reads DF0" only when DF0 holds a disk:
  // otherwise it would cancel the reset that rescues a disk inserted later.
  poll(CMD_RDTRK << 8 | 0x42);
  CHECK(noted == 0);
  df[0].status = DSK_INSERTED;
  poll(CMD_RDTRK << 8 | 0x42);
  CHECK(noted == 1);
  poll(CMD_WRTRK << 8 | 0x07);
  CHECK(noted == 0);
  poll((1 << 6 | CMD_RDTRK) << 8);  // DF1, empty
  CHECK(noted == 0);

  if (!failures) printf("test_core_poll_io: all checks passed\n");
  return failures != 0;
}
