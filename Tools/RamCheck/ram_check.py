"""Measure the RAM a PanelDue CICHR build needs at start-up, without hardware.

Runs the firmware's own start-up code in the unicorn ARM emulator:
C++ static constructors, FlashData::SetDefaults, UI::InitColourScheme and UI::CreateFields.
It then reads the bump allocator's heap pointer and how deep the stack went, and prints
the RAM left for the stack reserve and for objects created later (tools, axes, heaters).

Usage: python ram_check.py <build-dir-or-elf> [...]
Needs: python -m pip install unicorn, and the Arm GNU toolchain (for nm).
"""
import os
import struct
import subprocess
import sys

from unicorn import Uc, UcError, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_PC

NM = os.environ.get("ARM_NM", r"C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin\arm-none-eabi-nm.exe")
RAM_BASE = 0x20000000
STACK_RESERVE = 2048            # Hardware/Mem.cpp StackReserve
STOP = 0x10000000               # return address that ends a call
PAINT = 0xA5


def symbols(elf):
    out = subprocess.run([NM, "-C", elf], capture_output=True, text=True, check=True).stdout
    syms = {}
    for line in out.splitlines():
        parts = line.split(" ", 2)
        if len(parts) == 3:
            syms.setdefault(parts[2], int(parts[0], 16))
    return syms


def load_segments(uc, data):
    e_phoff, = struct.unpack_from("<I", data, 28)
    e_phentsize, e_phnum = struct.unpack_from("<HH", data, 42)
    for i in range(e_phnum):
        p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, _, _ = struct.unpack_from("<8I", data, e_phoff + i * e_phentsize)
        if p_type != 1 or p_memsz == 0:
            continue
        seg = data[p_offset:p_offset + p_filesz] + b"\0" * (p_memsz - p_filesz)
        uc.mem_write(p_vaddr, seg)


def call(uc, addr, *args, limit=400_000_000):
    for reg, val in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2), args):
        uc.reg_write(reg, val & 0xFFFFFFFF)
    uc.reg_write(UC_ARM_REG_LR, STOP | 1)
    uc.emu_start(addr | 1, STOP, count=limit)


def check(elf):
    data = open(elf, "rb").read()
    syms = symbols(elf)
    ram_end = syms["_estack"]
    end = syms["_end"]
    uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    uc.mem_map(0x00400000, 0x00100000)                    # flash
    # Map 128 KB and put the stack above the real RAM, so a build that does not fit still runs to
    # the end and shows how much is missing instead of stopping at the first failed allocation.
    uc.mem_map(RAM_BASE, 0x20000)                         # SRAM (real size: ram_end)
    uc.mem_map(0x40000000, 0x00100000)                    # peripherals (read as written / zero)
    uc.mem_map(0xE0000000, 0x00100000)                    # system control space
    uc.mem_map(STOP, 0x1000)
    uc.mem_write(STOP, b"\x00\xbf" * 8)                   # NOPs
    load_segments(uc, data)
    sp_top = RAM_BASE + 0x20000 - 64
    uc.mem_write(end, bytes([PAINT]) * (sp_top - end))    # paint heap and stack area
    uc.reg_write(UC_ARM_REG_SP, sp_top)

    oom = []
    oom_addr = syms.get("OutOfMemory(unsigned int)")      # missing before v1.1.0

    def on_oom(u, address, size, user):
        oom.append(u.reg_read(UC_ARM_REG_R0))
        u.emu_stop()
    if oom_addr is not None:
        uc.hook_add(UC_HOOK_CODE, on_oom, begin=oom_addr, end=oom_addr + 1)

    try:
        call(uc, syms["__libc_init_array"])
        call(uc, syms["FlashData::SetDefaults()"], syms["nvData"])
        colours = syms["colourSchemes"]
        call(uc, syms["UI::InitColourScheme(ColourScheme const*)"], colours)
        call(uc, syms["UI::CreateFields(unsigned long, ColourScheme const&, unsigned long)"], 0, colours, 5000)
    except UcError as ex:
        pc = uc.reg_read(UC_ARM_REG_PC)
        return dict(error=f"{ex} at pc 0x{pc:08x}")
    if oom:
        return dict(error=f"OutOfMemory, short by {oom[0]} bytes")

    heap_ptr_addr = syms["heap"]
    heap_end, = struct.unpack("<I", uc.mem_read(heap_ptr_addr, 4))
    # Deepest stack use: lowest byte below sp_top that is no longer the paint value
    region = bytes(uc.mem_read(heap_end, sp_top - heap_end))
    i = 0
    while i < len(region) and region[i] == PAINT:
        i += 1
    stack_low = heap_end + i
    return dict(ram=ram_end - RAM_BASE, static=end - RAM_BASE, heap=heap_end - end,
                stack_used=sp_top - stack_low, free=ram_end - heap_end - STACK_RESERVE)


def main():
    for arg in sys.argv[1:]:
        elf = os.path.join(arg, "paneldue.elf") if os.path.isdir(arg) else arg
        name = os.path.basename(os.path.dirname(os.path.abspath(elf)))
        r = check(elf)
        if "error" in r:
            print(f"{name:<14} ERROR {r['error']}")
        else:
            print(f"{name:<14} RAM {r['ram']:6}  static {r['static']:6}  UI heap {r['heap']:6}  "
                  f"start-up stack {r['stack_used']:5}  free after {STACK_RESERVE} B stack reserve {r['free']:6}")


if __name__ == "__main__":
    main()
