#!/usr/bin/env python3
"""Execute the actual XScale RAM image against mocked SDRAM, OSCR and inherited LCD."""
import pathlib
import struct
import sys
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM, UC_PROT_READ
from unicorn.arm_const import UC_CPU_ARM_PXA255, UC_CPU_ARM_PXA270, UC_ARM_REG_R0, UC_ARM_REG_CPSR, UC_ARM_REG_PC

ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from pxa_ram_plan import read_image, plan, simulated_info
IMAGE=read_image(ROOT/'build/tessera-pxa255-ram.elf', ROOT/'build/tessera-pxa255-ram.bin')
CODE=IMAGE.payload
ENTRY=IMAGE.entry
RAM_BYTES=0x800000
IMAGE_MAP_BYTES=(IMAGE.stack_top-ENTRY+0xfff)&~0xfff
INFO=0xa0010000
FB=0xa0200000
MAIL=0xa0300000
STRIDE=512
TIMER=0x40a00000
def pack(*v):return struct.pack('<'+'I'*len(v),*v)
def machine(flags=15,fb=FB,cpu=UC_CPU_ARM_PXA255):
 u=Uc(UC_ARCH_ARM,UC_MODE_ARM)
 u.ctl_set_cpu_model(cpu)
 # Only explicitly assigned memory regions exist. An unexpected peripheral
 # access or write to a boot-info page will fault rather than silently pass.
 u.mem_map(INFO,0x1000)
 u.mem_map(ENTRY,IMAGE_MAP_BYTES)
 u.mem_map(FB,0x28000)
 u.mem_map(MAIL,0x1000)
 u.mem_write(ENTRY,CODE)
 if flags==15 and fb==FB:
  plan(IMAGE,RAM_BYTES,INFO,fb,STRIDE,STRIDE*320,MAIL)
 u.mem_write(INFO,simulated_info(RAM_BYTES,fb,STRIDE,STRIDE*320,MAIL,flags))
 u.mem_protect(INFO,0x1000,UC_PROT_READ)
 clock={'ticks':0xffff0000,'reads':0}
 def read(uc,off,size,opaque):
  assert (off,size)==(0x10,4),(off,size)
  clock['ticks']=(clock['ticks']+36864)&0xffffffff
  clock['reads']+=1
  return clock['ticks']
 def write(uc,off,size,value,opaque):
  raise AssertionError('PXA timer write forbidden')
 u.mmio_map(TIMER,0x1000,read,None,write,None)
 u.reg_write(UC_ARM_REG_CPSR,0xd3)
 u.reg_write(UC_ARM_REG_R0,INFO)
 u.reg_write(UC_ARM_REG_PC,ENTRY)
 return u,clock
def state(u):return struct.unpack('<15I',u.mem_read(MAIL,60))
def run(u,count=1800000):
 u.emu_start(u.reg_read(UC_ARM_REG_PC),0,count=count)
def event(u,seq,kind,key=0,x=0,y=0,down=0):
 u.mem_write(MAIL+9*4,pack(kind,key,x,y,down))
 u.mem_write(MAIL+8*4,pack(seq))
 for _ in range(10):
  run(u)
  if state(u)[14]==seq:return state(u)
 raise AssertionError(('no acknowledgement',state(u)))
u,clock=machine()
for _ in range(16):
 run(u)
 if state(u)[2]==2 and state(u)[5]>=1:break
s=state(u)
assert s[0:3]==(0x4d534f54,1,2) and s[3]>>24==0x69 and s[5]>=1,s
assert clock['reads']>20
pixels=bytes(u.mem_read(FB,STRIDE*320))
# Verify 16-bit color, nontrivial rendering and row padding was not touched.
assert struct.unpack_from('<H',pixels)[0]==0x038c
assert len(set(struct.iter_unpack('<H',pixels)))>=7
assert all(pixels[r*STRIDE+480:(r+1)*STRIDE]==bytes(32) for r in range(320))
print('PXA255 instruction execution; CPUID=%08x, generation=%d, population=%d, timer reads=%d' %(s[3],s[5],s[6],clock['reads']))
s=event(u,1,1,ord(' '))
# Acknowledge may precede the render/stat update. Give the main loop time.
run(u);g=state(u)[5];run(u);assert state(u)[5]==g
event(u,2,1,ord('c'));run(u);assert state(u)[6]==0
event(u,3,2,x=40,y=48,down=1);run(u);assert state(u)[6]==1
event(u,4,2,x=60,y=48,down=1);run(u);assert state(u)[6]==6
event(u,5,2,x=60,y=48,down=0)
event(u,6,1,ord('o'));run(u);assert state(u)[6]==0
print('Mailbox pause, clear, interpolated touch and undo passed')
for flags,fb in [(0,FB),(15,ENTRY),(15,0x44000000)]:
 bad,bc=machine(flags,fb)
 run(bad,500000)
 assert state(bad)[0]==0 and bc['reads']==0 and bytes(bad.mem_read(FB,16))==bytes(16)
print('PASS invalid handoffs halted without LCD, timer or mailbox access')
wrong,wc=machine(cpu=UC_CPU_ARM_PXA270);run(wrong,500000)
assert state(wrong)[2]==0x80000001 and wc['reads']==0
print('PASS wrong processor refused before SoC timer access')
print('PASS PXA255 CPU-model executable; mock peripherals only, not iPAQ hardware qualification')
