#!/usr/bin/env python3
"""Create a small FAT16 image; writes only the requested new regular file."""
import argparse
from pathlib import Path
import struct
SECTORS=32768
FAT=32
ROOT=65
DATA=97
CLUSTER=2048
def create(path,rle,snapshot=None):
 files=[(b'TESSERA RLE',rle)]
 if snapshot is not None:files.append((b'TESSERA SAV',snapshot))
 if any(not d or len(d)>8192 for _,d in files):raise ValueError('Files must contain 1..8192 bytes')
 img=bytearray(SECTORS*512)
 img[:3]=b'\xeb\x3c\x90';img[3:11]=b'TESSERA '
 struct.pack_into('<HBHBHHBHHHII',img,11,512,4,1,2,512,SECTORS,0xf8,FAT,32,64,0,0)
 img[36]=0x80;img[38]=0x29;img[43:54]=b'TESSERA    ';img[54:62]=b'FAT16   '
 img[510:512]=b'\x55\xaa'
 fat=bytearray(FAT*512);struct.pack_into('<HH',fat,0,0xfff8,0xffff)
 cl=2
 for idx,(name,data) in enumerate(files):
  n=(len(data)+CLUSTER-1)//CLUSTER
  for i in range(n):
   struct.pack_into('<H',fat,2*(cl+i),cl+i+1 if i+1<n else 0xffff)
  off=ROOT*512+idx*32
  img[off:off+11]=name;img[off+11]=0x20
  struct.pack_into('<HI',img,off+26,cl,len(data))
  pos=DATA*512+(cl-2)*CLUSTER;img[pos:pos+len(data)]=data;cl+=n
 img[512:512+len(fat)]=fat;img[(1+FAT)*512:(1+2*FAT)*512]=fat
 with Path(path).open('xb') as f:f.write(img)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('image',type=Path);p.add_argument('rle',type=Path);p.add_argument('--snapshot',type=Path);a=p.parse_args()
 create(a.image,a.rle.read_bytes(),a.snapshot.read_bytes() if a.snapshot else None)
