// Host-side tests of cursor movement and key selection in the REAL on-screen
// keyboard (src/MPUBIOS/app/minimig_osd_keyboard.cpp), driven through mock
// controller registers.
//
// Compile and run with:
//   g++ -std=c++14 -Itests/firmware_support -Isrc/MPUBIOS/drivers/KMIO -Isrc/MPUBIOS/app tests/test_osd_keyboard_firmware.cpp -o /tmp/test_osd_keyboard_firmware && /tmp/test_osd_keyboard_firmware

#include <cstdint>
#include <cstdio>
#include <string>

#define UIO_KEYBOARD 0x05
void OsdWriteDirect(int column, const char *s, bool invert = false);
#include "../src/MPUBIOS/app/minimig_osd_keyboard.cpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static uint32_t pad = 0;
static int sent_key = -1;
static std::string marked, visible;  // highlighted text of the row being drawn, and of the whole picture

uint32_t mock_afp_reg_read(int) { return 0; }
uint32_t mock_controller_key_read(int idx) { return idx == 1 ? pad : 0; }
uint32_t mock_controller_joy_read(int) { return 0; }
uint32_t mock_controller_trig_read(int) { return 0; }
uint32_t mock_core_output_read(void) { return 0; }
void mock_core_output_write(uint32_t) {}
void OsdClear() { marked.clear(); }
void OsdUpdate(int row) { if (row <= 1) visible.clear(); visible += marked; marked.clear(); }
void OsdWrite(const char *) {}
void OsdWriteDirect(int, const char *s, bool invert) { if (invert) marked += s; }
void OsdDisable() {}
void InfoEnable(int, int, int, int, int, int) {}
void input_allow_osd(bool) {}
uint8_t HPS_spi_uio_cmd8(uint8_t cmd, uint8_t parm) { if (cmd == UIO_KEYBOARD) sent_key = parm; return 0; }

enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, A = 0x10, SELECT = 0x4000 };
static void press(uint32_t key) {
  pad = key; OSD_Keyboard_process();
  pad = 0; OSD_Keyboard_process();
}
static int selected() {
  sent_key = -1;
  pad = A; OSD_Keyboard_process();
  const int key = sent_key;
  pad = 0; OSD_Keyboard_process();
  return key;
}

int main() {
  press(SELECT);  // opens on the space bar
  CHECK(selected() == AMIGA_SPACE);

  static const uint8_t first[6] = { AMIGA_ESC, AMIGA_BACKTICK, AMIGA_TAB, AMIGA_CAPSLOCK, AMIGA_LSHIFT, AMIGA_CTRL };
  static const uint8_t last[6] = { AMIGA_HELP, AMIGA_DELETE, AMIGA_BACKSLASH, AMIGA_RETURN, AMIGA_UP, AMIGA_RIGHT };
  static const int keys[6] = { 12, 15, 14, 13, 13, 9 };
  for (int row = 5; row >= 0; row--) {
    // Issue #43: the cursor wraps across both edges of a row.
    for (int i = 0; i < 20 && selected() != first[row]; i++) press(LEFT);
    CHECK(selected() == first[row]);
    press(LEFT);
    CHECK(selected() == last[row]);
    press(RIGHT);
    CHECK(selected() == first[row]);
    // Every stop in the row is a key that is highlighted and does something.
    for (int i = 0; i < keys[row]; i++) {
      CHECK(selected() != AMIGA_UNKNOWN);
      press(RIGHT);
      std::string text = visible;
      CHECK(text.find_first_not_of(' ') != std::string::npos);
      if (selected() == AMIGA_HELP) CHECK(text == "HELP");
    }
    CHECK(selected() == first[row]);
    press(UP);
  }
  if (!failures) printf("PASS test_osd_keyboard_firmware\n");
  return failures != 0;
}
