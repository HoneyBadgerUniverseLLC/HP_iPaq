#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
import dataclasses
import pathlib
import sys
import tempfile
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
from pxa_ram_plan import read_image, plan, Span, BASE

root = pathlib.Path(__file__).resolve().parents[1]
elf = root / "build/tessera-pxa255-ram.elf"
binfile = root / "build/tessera-pxa255-ram.bin"
image = read_image(elf, binfile)
args = dict(ram_bytes=0x800000, info=BASE+0x10000, fb=BASE+0x200000,
            stride=512, fb_bytes=512*320, mail=BASE+0x300000,
            reserved=(Span("mock LCD descriptor", BASE+0x310000, 32),))
assert len(plan(image, **args)) == 5

def reject(**changes):
    opts = dict(args)
    opts.update(changes)
    try:
        plan(image, **opts)
    except ValueError:
        return
    raise AssertionError(changes)

reject(info=image.bss_start)
reject(mail=image.stack_top-4)
reject(fb=image.entry)
reject(info=args["info"]+1)
reject(fb=args["fb"]+1)
reject(stride=481)
reject(fb_bytes=1)
reject(ram_bytes=0xffffffff)
reject(ram_bytes=0x100000)
reject(fb=0xfffffff0)
reject(reserved=(Span("descriptor", args["fb"]+64, 32),))
reject(reserved=(Span("descriptor", BASE-4, 8),))
reject(reserved=(Span("empty", BASE, 0),))
reject(reserved=(Span("a", BASE, 32),Span("b", BASE+16, 32)))
try:
    plan(dataclasses.replace(image, stack_top=image.bss_end), **args)
except ValueError:
    pass
else:
    raise AssertionError("missing stack reservation")
with tempfile.TemporaryDirectory() as d:
    bad = pathlib.Path(d) / "bad.bin"
    bad.write_bytes(image.payload + b"X")
    try:
        read_image(elf, bad)
    except ValueError:
        pass
    else:
        raise AssertionError("mismatched ELF/bin accepted")
    badelf = pathlib.Path(d) / "bad.elf"
    raw = bytearray(elf.read_bytes())
    raw[24] ^= 4
    badelf.write_bytes(raw)
    try:
        read_image(badelf, binfile)
    except ValueError:
        pass
    else:
        raise AssertionError("inconsistent ELF entry accepted")
print(f"PASS offline RAM plan: entry={image.entry:08x} BSS={image.bss_start:08x}..{image.bss_end:08x} stack_top={image.stack_top:08x}")
print("PASS 17 negative layout/artifact tests")
