/*
  VitaTweaks: NoLockScreen
  Copyright (C) 2018, TheFloW

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/avconfig.h>
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <taihen.h>

#define BOOT_AWAKE_SECONDS 30

static SceUID hookid = -1;
static SceUID tick_thid = -1;
static volatile int tick_stop = 0;

static int user_input(void) {
  SceCtrlData pad;
  SceTouchData touch;
  if (sceCtrlPeekBufferPositive(0, &pad, 1) > 0 && pad.buttons)
    return 1;
  if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1) > 0 && touch.reportNum > 0)
    return 1;
  return 0;
}

static int tick_thread(SceSize args, void *argp) {
  int elapsed_ms = 0;
  while (!tick_stop && !user_input()) {
    if (elapsed_ms % 1000 == 0) {
      sceAVConfigMuteOn();
      if (elapsed_ms < BOOT_AWAKE_SECONDS * 1000)
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
    }
    sceKernelDelayThread(100 * 1000);
    elapsed_ms += 100;
  }

  int vol = -1;
  if (sceAVConfigGetSystemVol(&vol) >= 0)
    sceAVConfigSetSystemVol(vol);

  return sceKernelExitDeleteThread(0);
}

static void start_tick_thread(void) {
  tick_thid = sceKernelCreateThread("NoLockScreenTick", tick_thread, 0x10000100, 0x1000, 0, 0, NULL
  );
  if (tick_thid >= 0)
    sceKernelStartThread(tick_thid, 0, NULL);
}

void _start() __attribute__ ((weak, alias("module_start")));
int module_start(SceSize args, void *argp) {
  tai_module_info_t info;
  info.size = sizeof(info);
  if (taiGetModuleInfo("SceShell", &info) >= 0) {
    uint32_t movs_a1_1_nop_opcode = 0xBF002001;

    switch (info.module_nid) {
      case 0x0552F692: // 3.60 retail
        hookid = taiInjectData(info.modid, 0, 0x2361D2, &movs_a1_1_nop_opcode, sizeof(movs_a1_1_nop_opcode));
        break;

      case 0x6CB01295: // 3.60 PDEL
        hookid = taiInjectData(info.modid, 0, 0x229BF0, &movs_a1_1_nop_opcode, sizeof(movs_a1_1_nop_opcode));
        break;
      
      case 0xEAB89D5C: // 3.60 PTEL
        hookid = taiInjectData(info.modid, 0, 0x22E606, &movs_a1_1_nop_opcode, sizeof(movs_a1_1_nop_opcode));
        break;

      case 0x5549BF1F: // 3.65 retail
      case 0x34B4D82E: // 3.67 retail
      case 0x12DAC0F3: // 3.68 retail
      case 0x0703C828: // 3.69 retail
      case 0x2053B5A5: // 3.70 retail
      case 0xF476E785: // 3.71 retail
      case 0x939FFBE9: // 3.72 retail
      case 0x734D476A: // 3.73 retail
        hookid = taiInjectData(info.modid, 0, 0x23626E, &movs_a1_1_nop_opcode, sizeof(movs_a1_1_nop_opcode));
        break;

      case 0xE6A02F2B: // 3.65 PDEL
        hookid = taiInjectData(info.modid, 0, 0x229C8C, &movs_a1_1_nop_opcode, sizeof(movs_a1_1_nop_opcode));
        break;

      case 0x587F9CED: // 3.65 PTEL
        hookid = taiInjectData(info.modid, 0, 0x22E6A2, &movs_a1_1_nop_opcode, sizeof(movs_a1_1_nop_opcode));
        break;
    }
  }

  start_tick_thread();

  return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, void *argp) {
  tick_stop = 1;
  if (tick_thid >= 0) {
    SceUInt timeout = 2 * 1000 * 1000; // 2 seconds in microseconds
    sceKernelWaitThreadEnd(tick_thid, NULL, &timeout);
  }

  if (hookid >= 0)
    taiInjectRelease(hookid);

  return SCE_KERNEL_STOP_SUCCESS;
}
