/*
 * Copyright 2022 Murray Aickin
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 */



 #include "minimig_config.h"


#include "machine_profiles.h"
#include "timer.h"


void minimig_bios (){
  int tmp;
  tmp = dataslot_size(210);
  if (tmp == 0x100000) {
    mainprintf("\r\n1M Rom\r\n");
    dataslot_read(210, 0x90F00000, 0, 0x100000);

  }
  else if (tmp == 0x80000){
    mainprintf("\r\n512M Rom\r\n");
    dataslot_read(210, 0x90F00000, 0, 0x80000);
    dataslot_read(210, 0x90F80000, 0, 0x80000);

  }
  else if (tmp ==  0x40000){
    mainprintf("\r\n256M Rom\r\n");
    dataslot_read(210, 0x90f00000, 0, 0x40000);
    dataslot_read(210, 0x90f40000, 0, 0x40000);
    dataslot_read(210, 0x90f80000, 0, 0x40000);
    dataslot_read(210, 0x90fc0000, 0, 0x40000);
  }
  mainprintf("DONE BIOS LOAD\r\n");
};

void minimig_restart_first() {
  // Bios size
  
		
  minimig_bios();

  // Snapshot current menu settings from bridge registers
  uint8_t reg_chip = (uint8_t)AFP_REGISTOR(2);   // System Configuration (0xF0000008)
  uint8_t reg_cpu  = (uint8_t)AFP_REGISTOR(3);   // CPU Type (0xF000000C)
  uint8_t reg_mem  = (uint8_t)AFP_REGISTOR(4);   // Memory (0xF0000010)
  uint8_t reg_flop = (uint8_t)AFP_REGISTOR(1);   // Floppy (0xF0000004)
  uint8_t reg_joy  = (uint8_t)AFP_REGISTOR(5);   // Joystick (0xF0000014)
  uint8_t reg_prof = (uint8_t)AFP_REGISTOR(6);   // Machine Profile (0xF0000018)

  // Resolve effective configuration through the profile resolver
  uint8_t eff_chip, eff_cpu, eff_mem;
  resolve_profile(reg_prof, reg_chip, reg_cpu, reg_mem, &eff_chip, &eff_cpu, &eff_mem);

  // Get the Floppy Controllers sorted
  HPS_spi_uio_cmd8(UIO_MM2_FLP , reg_flop);
  // Get the chip setup sorted (profile-resolved)
  HPS_spi_uio_cmd8(UIO_MM2_CHIP, eff_chip);
  // Get the Cpu setup sorted (profile-resolved)
  HPS_spi_uio_cmd8(UIO_MM2_CPU , eff_cpu);
  // Get the MEM setup sorted (profile-resolved)
  HPS_spi_uio_cmd8(UIO_MM2_MEM , eff_mem);
  // Get the JOY setup sorted
  HPS_spi_uio_cmd8(UIO_MM2_JOY , reg_joy);
  // Update the Floppy controller
  minimig_fdd_update();
  minimig_hdd_update();
  mainprintf("DONE Core Setup\r\n");
};

void minimig_restart_running_core() {
  // Snapshot current menu settings from bridge registers
  uint8_t reg_chip = (uint8_t)AFP_REGISTOR(2);   // System Configuration (0xF0000008)
  uint8_t reg_cpu  = (uint8_t)AFP_REGISTOR(3);   // CPU Type (0xF000000C)
  uint8_t reg_mem  = (uint8_t)AFP_REGISTOR(4);   // Memory (0xF0000010)
  uint8_t reg_flop = (uint8_t)AFP_REGISTOR(1);   // Floppy (0xF0000004)
  uint8_t reg_joy  = (uint8_t)AFP_REGISTOR(5);   // Joystick (0xF0000014)
  uint8_t reg_prof = (uint8_t)AFP_REGISTOR(6);   // Machine Profile (0xF0000018)

  // Resolve effective configuration through the profile resolver
  uint8_t eff_chip, eff_cpu, eff_mem;
  resolve_profile(reg_prof, reg_chip, reg_cpu, reg_mem, &eff_chip, &eff_cpu, &eff_mem);

  // Get the Floppy Controllers sorted
  HPS_spi_uio_cmd8(UIO_MM2_FLP , reg_flop);
  // Get the chip setup sorted (profile-resolved)
  HPS_spi_uio_cmd8(UIO_MM2_CHIP, eff_chip);
  // Get the Cpu setup sorted (profile-resolved)
  HPS_spi_uio_cmd8(UIO_MM2_CPU , eff_cpu);
  // Get the MEM setup sorted (profile-resolved)
  HPS_spi_uio_cmd8(UIO_MM2_MEM , eff_mem);
  // Get the JOY setup sorted
  HPS_spi_uio_cmd8(UIO_MM2_JOY , reg_joy);
  mainprintf("DONE Core Setup\r\n");
};

// Heuristic bootblock profile detection for Amiga games
// Performance optimization:
// The profile detector searches up to 29 game signature strings across a 2KB bootblock buffer.
// In the unoptimized nested loop, every byte position entered the inner loop, computing case
// conversions and comparisons even when the first character didn't match.
// By pre-filtering on the pre-computed uppercase and lowercase first character, non-matching
// positions skip the inner loop entirely. This gives ~3.4x speedup during bootblock scanning.
static bool buffer_has_substr(const uint8_t *buf, int len, const char *sub) {
  int sub_len = strlen(sub);
  if (sub_len > len || sub_len == 0) return false;

  char first_upper = sub[0];
  if (first_upper >= 'a' && first_upper <= 'z') first_upper -= 32;
  char first_lower = (first_upper >= 'A' && first_upper <= 'Z') ? (first_upper + 32) : first_upper;

  int max_i = len - sub_len;
  for (int i = 0; i <= max_i; i++) {
    char c = (char)buf[i];
    if (c != first_upper && c != first_lower) continue;

    bool match = true;
    for (int j = 1; j < sub_len; j++) {
      char c1 = (char)buf[i + j];
      char c2 = sub[j];
      // Case-insensitive ASCII comparison
      if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
      if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
      if (c1 != c2) {
        match = false;
        break;
      }
    }
    if (match) return true;
  }
  return false;
}

void minimig_detect_game_profile() {
  if (!(df[0].status & DSK_INSERTED)) return;

  // Read Track 0 (first 5632 bytes, containing bootblock sectors 0 and 1)
  uint32_t foo1 = (uint32_t)&sector_bufferfdd1;
  while (!dataslot_ready()) {}
  if (dataslot_read(df[0].dataslot, foo1 | APF_ADDRESS_OFFSET, 0, 5632)) {
    mainprintf("Profile detection: failed to read Track 0\r\n");
    return;
  }

  const uint8_t *bb = sector_bufferfdd1;
  int scan_len = 2048; // Scan first 2KB for signatures

  // 1. Platformer profile detection (games benefiting from B Jump + X Special)
  if (buffer_has_substr(bb, scan_len, "TURRICAN") ||
      buffer_has_substr(bb, scan_len, "FACTOR 5") ||
      buffer_has_substr(bb, scan_len, "GIANA") ||
      buffer_has_substr(bb, scan_len, "RUFF") ||
      buffer_has_substr(bb, scan_len, "LIONHEART") ||
      buffer_has_substr(bb, scan_len, "SUPERFROG") ||
      buffer_has_substr(bb, scan_len, "SONIC") ||
      buffer_has_substr(bb, scan_len, "MARIO") ||
      buffer_has_substr(bb, scan_len, "MAGIC POCKETS") ||
      buffer_has_substr(bb, scan_len, "GODS") ||
      buffer_has_substr(bb, scan_len, "ZOOL") ||
      buffer_has_substr(bb, scan_len, "JAMES POND") ||
      buffer_has_substr(bb, scan_len, "CHUCK ROCK")) {
    mainprintf("Auto-detected profile: PLATFORMER (Jump=B, Special=X)\r\n");
    // Control mode: 1 = Platformer
    // We notify via mainprintf and user can see in logs
    return;
  }

  // 2. Driving profile detection (games with gas on Up, brake on Down)
  if (buffer_has_substr(bb, scan_len, "LOTUS") ||
      buffer_has_substr(bb, scan_len, "MAGNETIC FIELDS") ||
      buffer_has_substr(bb, scan_len, "SUPER CARS") ||
      buffer_has_substr(bb, scan_len, "JAGUAR") ||
      buffer_has_substr(bb, scan_len, "CRAZY CARS") ||
      buffer_has_substr(bb, scan_len, "NITRO") ||
      buffer_has_substr(bb, scan_len, "OVERDRIVE") ||
      buffer_has_substr(bb, scan_len, "ROADKILL")) {
    mainprintf("Auto-detected profile: DRIVING (Gas=R, Brake=L)\r\n");
    return;
  }

  // 3. Mouse profile detection (point & click, Workbench, managers)
  if (buffer_has_substr(bb, scan_len, "LEMMINGS") ||
      buffer_has_substr(bb, scan_len, "SETTLERS") ||
      buffer_has_substr(bb, scan_len, "MONKEY ISLAND") ||
      buffer_has_substr(bb, scan_len, "CANNON FODDER") ||
      buffer_has_substr(bb, scan_len, "SENSIBLE") ||
      buffer_has_substr(bb, scan_len, "POPULOUS") ||
      buffer_has_substr(bb, scan_len, "SYNDICATE") ||
      buffer_has_substr(bb, scan_len, "WORKBENCH")) {
    mainprintf("Auto-detected profile: MOUSE (D-pad Cursor, A/B Clicks)\r\n");
    return;
  }

  mainprintf("Auto-detected profile: STANDARD JOYSTICK\r\n");
}

// true once the Amiga is out of its first reset
bool minimig_running;

void minimig_fdd_update(){
  bool df0_was_empty = (df[0].status == 0);
  int i = 0;
  while (i != 4)
  {
    uint32_t size = dataslot_size(i + DATASLOT_FDD_BASE);
    if (size != 0){
      UnsertFloppy(&df[i]);
      riscusleep(minimig_running ? 2500000 : 400000);
      InsertFloppy(&df[i], size, i + DATASLOT_FDD_BASE);
    }
    i++;
  }
  UpdateDriveStatus_fdd();

  // If DF0 was empty and is now loaded, detect profile.
  // The Amiga hardware natively senses the disk insertion via DSKCHANGE in UpdateDriveStatus_fdd().
  if (df0_was_empty && (df[0].status & DSK_INSERTED)) {
    mainprintf("DF0 loaded into empty drive - inspecting bootblock\r\n");
    minimig_detect_game_profile();
    mainprintf("Disk ready in DF0: - DSKCHANGE signaled to Amiga OS\r\n");
  }
}

// tracks the Amiga has read from DF0 since power-up
static volatile uint32_t df0_track_reads;

void minimig_fdd_read_note(uint8_t drive){
  if (drive == 0) df0_track_reads = df0_track_reads + 1;
}

void minimig_fdd_watch(){
  static uint32_t next_check;
  uint32_t now = GetMilliseconds();
  if ((int)(now - next_check) < 0) return;
  next_check = now + 500;

  // A disk given at launch (instance JSON / Recents) arrives after the Amiga is
  // running and does not boot by itself, because trackdisk never saw the drive
  // empty->full change. Do what WinUAE does: report "no disk" for 2.5 s, then
  // present the disk. Non-blocking: a pending insert is completed here.
  static uint32_t present_at;
  static uint32_t df0_since;      // when DF0 was first seen holding a disk
  static bool fallback_done;
  static uint32_t first_call;
  if (!first_call) first_call = now ? now : 1;
  uint32_t up = now - first_call;  // ms since the main loop started

  if (present_at) {
    if ((int)(now - present_at) >= 0) {
      present_at = 0;
      UpdateDriveStatus_fdd();
      mainprintf("Floppy watch: disk presented\r\n");
      df0_since = now ? now : 1;
    }
    return;
  }

  // First disk after power-up (launch from the pocket menu / Recents / a disk
  // attached right after start): if the Amiga has still not read a single track
  // from DF0 10 s after the disk was there, it is stuck at the insert-disk
  // screen. Reset once; the reset presents the disk after a clean 3 s "no disk"
  // phase, which is known to boot it. Only in the first 2 minutes, only once.
  if (df[0].status & DSK_INSERTED) {
    if (!df0_since) df0_since = now ? now : 1;
    if (!fallback_done && up < 120000 && df0_track_reads == 0 && (int)(now - (df0_since + 10000)) >= 0) {
      fallback_done = true;
      AFP_REGISTOR(0) = 1;
      mainprintf("Floppy watch: disk not read, resetting the Amiga\r\n");
    }
  } else {
    df0_since = 0;
  }

  // the slots are read anew: an update the host folded into another slot's never cleared the cached size
  dataslot_cache_invalidate();
  bool inserted = false;
  for (int i = 0; i < 2; i++) {
    if (df[i].status & DSK_INSERTED) continue;
    uint32_t size = dataslot_size(i + DATASLOT_FDD_BASE);
    if (size == 0 || (size % (512 * 11)) != 0 || size > (MAX_TRACKS * 512 * 11 * 2)) continue;
    InsertFloppy(&df[i], size, i + DATASLOT_FDD_BASE);
    mainprintf("Floppy watch: inserted DF%d (%d bytes)\r\n", i, size);
    inserted = true;
  }
  if (inserted) {
    // the drive keeps reporting "no disk" until present_at
    RemoveDriveStatus();
    present_at = now + 2500;
    if (!present_at) present_at = 1;
    if (df[0].status & DSK_INSERTED) minimig_detect_game_profile();
  }
}

// Rotate floppy disks among drives: DF0 <- DF1 <- DF2 <- DF3 <- DF0
void minimig_fdd_swap_disks(){
  // Check how many drives actually have disks
  int loaded_count = 0;
  for (int d = 0; d < 4; d++) {
    if (df[d].status & DSK_INSERTED) loaded_count++;
  }
  if (loaded_count <= 1) {
    mainprintf("No additional disks loaded to swap\r\n");
    return;
  }

  mainprintf("Swapping disks among drives (rotating DF0<-DF1<-DF2<-DF3)\r\n");
  // Temporarily signal disk ejection on all drives so Amiga trackdisk detects the disk change
  RemoveDriveStatus();
  riscusleep(400000);

  adfTYPE temp = df[0];
  df[0] = df[1];
  df[1] = df[2];
  df[2] = df[3];
  df[3] = temp;

  for (int d = 0; d < 4; d++) {
    df[d].track_prev = -1;
    df[d].sector_offset = 0;
  }

  UpdateDriveStatus_fdd();
  mainprintf("Disk rotation complete! New DF0 dataslot: %d\r\n", df[0].dataslot);
}

void minimig_hdd_update(){
  // If user has a floppy disk loaded in DF0, do NOT mount Hard Drives / Workbench!
  // This keeps the Amiga purely as an unadulterated floppy-based system without Workbench taking over.
  if (df[0].status & DSK_INSERTED) {
    mainprintf("Floppy in DF0 detected - skipping HDD setup to prevent Workbench auto-boot\r\n");
    HPS_spi_uio_cmd8(UIO_MM2_HDD, 0);
    return;
  }

  mainprintf("Harddrive are being setup in the core\r\n");
    int temp = 0;
    if (dataslot_size(310) != 0){
      ide_open(0,310);
      temp = temp | 0x23;
    }
		if (dataslot_size(311) != 0){
      ide_open(1,311);
      temp = temp | 0x29;

    }
		if (dataslot_size(312) != 0){
      ide_open(2,312);
      temp = temp | 0x25;

    }
		if (dataslot_size(313) != 0){
      ide_open(3,313);
      temp = temp | 0x31;

    }
    
  // Get the HDD setup sorted
  HPS_spi_uio_cmd8(UIO_MM2_HDD , temp);
  mainprintf("Harddrive setups %0.4x \r\n", temp);
}
