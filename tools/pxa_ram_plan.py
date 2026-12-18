#!/usr/bin/env python3
"""Offline PXA255 RAM-layout checker; never accesses a device or emits flash media."""
# SPDX-License-Identifier: MIT
from dataclasses import dataclass
from pathlib import Path
import struct
import os
import subprocess
import tempfile

BASE = 0xa0000000
CAP = 0x04000000

@dataclass(frozen=True)
class Span:
    name: str
    start: int
    size: int

    @property
    def end(self):
        return self.start + self.size

@dataclass(frozen=True)
class Image:
    entry: int
    bss_start: int
    bss_end: int
    stack_top: int
    payload: bytes

def read_image(elf, binary, nm=None, objcopy=None):
    nm = nm or os.environ.get("PXA_NM", "arm-none-eabi-nm")
    objcopy = objcopy or os.environ.get("PXA_OBJCOPY", "arm-none-eabi-objcopy")
    with Path(elf).open("rb") as f:
        header = f.read(52)
    if (len(header) != 52 or header[:7] != b"\x7fELF\x01\x01\x01"
        or struct.unpack_from("<HHI", header, 16) != (2, 40, 1)):
        raise ValueError("expected little-endian ARM ELF32 executable")
    elf_entry, = struct.unpack_from("<I", header, 24)
    symbols = {}
    required = {"_start", "__image_begin", "__bss_start", "__bss_end", "__stack_top"}
    for line in subprocess.check_output([nm, "-P", str(elf)], text=True).splitlines():
        fields = line.split()
        if len(fields) >= 3 and fields[0] in required:
            if fields[0] in symbols:
                raise ValueError("duplicate image symbol")
            symbols[fields[0]] = int(fields[2], 16)
    if symbols.keys() != required or not elf_entry == symbols["_start"] == symbols["__image_begin"]:
        raise ValueError("missing or inconsistent entry symbols")
    raw = Path(binary).read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        rebuilt = Path(tmp) / "image.bin"
        subprocess.run([objcopy, "-O", "binary", str(elf), str(rebuilt)], check=True)
        if rebuilt.read_bytes() != raw:
            raise ValueError("binary does not match ELF")
    return Image(symbols["_start"], symbols["__bss_start"], symbols["__bss_end"],
                 symbols["__stack_top"], raw)

def plan(image, ram_bytes, info, fb, stride, fb_bytes, mail, reserved=()):
    """Validate caller-supplied physical layout, without claiming hardware readiness."""
    if not 0x100000 <= ram_bytes <= CAP or ram_bytes % 4096:
        raise ValueError("invalid SDRAM extent")
    if (not image.payload or image.entry % 4 or image.bss_start % 4
        or image.bss_end % 8 or image.stack_top % 8
        or not image.entry + len(image.payload) <= image.bss_start <= image.bss_end
        or image.stack_top - image.bss_end != 32768):
        raise ValueError("invalid image/BSS/stack extent")
    if info % 4 or mail % 4 or fb % 2 or not 480 <= stride <= 4096 or stride % 2:
        raise ValueError("invalid layout alignment/stride")
    if fb_bytes < stride * 320:
        raise ValueError("short framebuffer")
    spans = [Span("image+BSS+stack", image.entry, image.stack_top-image.entry),
             Span("boot info", info, 56), Span("framebuffer", fb, fb_bytes),
             Span("mailbox", mail, 60), *reserved]
    for i, a in enumerate(spans):
        if a.size <= 0 or a.start < BASE or a.end > BASE + ram_bytes:
            raise ValueError("outside SDRAM: " + a.name)
        for b in spans[:i]:
            if a.start < b.end and b.start < a.end:
                raise ValueError("overlap: " + a.name + " / " + b.name)
    return tuple(spans)

def simulated_info(ram_bytes, fb, stride, fb_bytes, mail, flags=15):
    """Mock-only ABI serialization; flags are not evidence of hardware readiness."""
    return struct.pack("<14I", 0x42534f54, 1, 56, flags, BASE, ram_bytes,
                       fb, stride, fb_bytes, 240, 320, 1, mail, 60)
