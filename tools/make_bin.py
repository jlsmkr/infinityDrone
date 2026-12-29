#!/usr/bin/env python3
"""Make a .bin for the web programmer (flash.daisy.audio) from an Arduino build.

usage: python3 tools/make_bin.py InfinityDrone.ino.bin InfinityDrone-v1.2.0.bin

The web programmer only accepts files whose first word, the initial stack
pointer in the vector table, is 0x20020000 (the top of DTCM, where libDaisy
puts the stack). The Arduino core puts the stack at the top of the AXI RAM
(0x24080000) instead. The very first instruction of the Arduino startup code
(Reset_Handler: ldr sp, =_estack) sets the stack pointer again anyway, before
anything is pushed, so this first word is never really used: it can be
changed without changing what the firmware does.
"""
import struct
import sys

ARDUINO_SP = 0x24080000
DAISY_SP = 0x20020000

src, dst = sys.argv[1], sys.argv[2]
data = bytearray(open(src, "rb").read())
sp, reset = struct.unpack_from("<II", data, 0)
if sp not in (ARDUINO_SP, DAISY_SP):
    sys.exit(f"unexpected stack pointer 0x{sp:08X}: is this the Arduino build of the sketch?")
if reset & 0xFFFE0000 != 0x08000000:
    sys.exit(f"unexpected reset vector 0x{reset:08X}: the sketch must run from internal flash")
if len(data) > 128 * 1024:
    sys.exit(f"{len(data)} bytes: too big for the 128 KB internal flash")
struct.pack_into("<I", data, 0, DAISY_SP)
open(dst, "wb").write(data)
print(f"{dst}: {len(data)} bytes, ready for flash.daisy.audio")
