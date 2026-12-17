#!/usr/bin/env python3
"""Boot the freestanding ARM reference image and verify serial and LCD."""
import os, pathlib, select, socket, subprocess, tempfile, time
root=pathlib.Path(__file__).resolve().parents[1]
image=root/'build/tessera-versatile.elf'
shot=root/'build/tessera-boot.ppm'
if shot.exists(): shot.unlink()
with tempfile.TemporaryDirectory(prefix='tessera-',dir='/tmp') as t:
 path=t+'/monitor'
 p=subprocess.Popen(['qemu-system-arm','-M','versatilepb','-cpu','arm926','-m','64M','-kernel',str(image),'-display','none','-serial','stdio','-monitor',f'unix:{path},server=on,wait=off','-audio','none'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
 buf=b''
 def expect(s, timeout=6):
  global buf
  s=s.encode()
  deadline=time.monotonic()+timeout
  while s not in buf and time.monotonic()<deadline:
   ready,_,_=select.select([p.stdout],[],[],.2)
   if ready:
    data=os.read(p.stdout.fileno(),4096)
    if not data: break
    buf+=data
  if s not in buf: raise AssertionError(f'missing {s!r}; received {buf!r}')
  before,suffix=buf.split(s,1); print((before+s).decode(errors='replace'),end='\n',flush=True);buf=suffix
 def key(c,s):
  p.stdin.write(c.encode());p.stdin.flush();expect(s)
 try:
  expect('TESSERA/OS 0.1 ALPHA - ARMv5TE bare metal')
  expect('STATUS mode=0 gen=0 pop=5 run=0')
  key('n','STATUS mode=0 gen=1 pop=5 run=0')
  key('c','STATUS mode=0 gen=0 pop=0 run=0')
  key('e','STATUS mode=0 gen=0 pop=1 run=0')
  key('m','STATUS mode=1 gen=0 pop=0 run=0')
  key('m','STATUS mode=2 gen=0 pop=0 run=0')
  key('m','STATUS mode=3 gen=0 pop=0 run=0')
  key('m','STATUS mode=4 gen=0 pop=0 run=0')
  key('n','STATUS mode=4 gen=1 pop=1 run=0')
  key('m','STATUS mode=0 gen=0 pop=0 run=0')
  key('p','STATUS mode=0 gen=0 pop=3 run=0')
  key(' ','STATUS mode=0 gen=0 pop=3 run=1')
  time.sleep(.75)
  p.stdin.write(b'?');p.stdin.flush();expect('STATUS mode=0 gen=')
  deadline=time.monotonic()+3
  while b'run=1' not in buf and time.monotonic()<deadline:
   ready,_,_=select.select([p.stdout],[],[],.2)
   if ready: buf+=os.read(p.stdout.fileno(),4096)
  gen=int(buf.split(b' ',1)[0]);assert gen>=1,buf
  print('Timer advanced:',gen,flush=True);buf=b''
  p.stdin.write(b' ');p.stdin.flush();expect('run=0')
  with socket.socket(socket.AF_UNIX,socket.SOCK_STREAM) as m:
   m.settimeout(3);m.connect(path);m.recv(2048)
   m.sendall(f'screendump "{shot}"\n'.encode())
   deadline=time.monotonic()+3
   while not shot.exists() and time.monotonic()<deadline:time.sleep(.05)
   assert shot.exists()
   time.sleep(.1)
  data=shot.read_bytes()
  header,dim,maxval,pixels=data.split(b'\n',3)
  assert (header,dim,maxval)==(b'P6',b'240 320',b'255'),(header,dim,maxval)
  assert len(pixels)==240*320*3
  colors=set(zip(pixels[0::3],pixels[1::3],pixels[2::3]));assert len(colors)>=5,len(colors)
  print('LCD screenshot:',shot,'color count:',len(colors),'header pixel:',tuple(pixels[:3]),flush=True)
  print('PASS freestanding ARM boot, serial control, all five modes, timer, 240x320 LCD')
 finally:
  p.terminate()
  try: p.wait(timeout=3)
  except subprocess.TimeoutExpired:p.kill();p.wait()
  err=p.stderr.read().decode(errors='replace')
  if err:print('QEMU diagnostics:',err.strip())
