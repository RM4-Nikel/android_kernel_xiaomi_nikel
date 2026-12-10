#!/usr/bin/env python3
"""Replace only the kernel of an unsigned legacy Android Boot; preserve ramdisk/header."""
import argparse, gzip, hashlib, json, struct, zlib
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--boot',required=True,type=Path)
p.add_argument('--kernel',required=True,type=Path)
p.add_argument('--output',required=True,type=Path)
a=p.parse_args()
b=a.boot.read_bytes(); k=a.kernel.read_bytes()
assert b[:8]==b'ANDROID!', 'Not an Android boot image'
ks,ka,rs,ra,ss,sa,ta,page,dt,unused=struct.unpack_from('<10I',b,8)
assert (ka,ra,ta,page,ss,dt)==(0x40080000,0x45000000,0x44000000,2048,0,0), 'Unexpected Nikel geometry'
align=lambda n:(n+page-1)//page*page
end=page+align(ks)+align(rs)
assert len(b)==end, 'Signed/padded/nonstandard template: inspect it first'
r=b[page+align(ks):page+align(ks)+rs]
gzip.decompress(r)
z=zlib.decompressobj(31); image=z.decompress(k)
assert z.eof and image[56:60]==b'ARM\x64', 'Not ARM64 Image.gz'
dtb=z.unused_data
assert len(dtb)>=8 and struct.unpack_from('>II',dtb)==(0xd00dfeed,len(dtb)), 'Invalid appended DTB'
h=bytearray(b[:page]);struct.pack_into('<I',h,8,len(k))
d=hashlib.sha1()
for section in (k,r,b''):
 d.update(section);d.update(struct.pack('<I',len(section)))
h[576:608]=d.digest()+bytes(12)
out=bytes(h)+k+bytes(align(len(k))-len(k))+r+bytes(align(rs)-rs)
assert len(out)<=16777216, 'Boot partition overflow'
with a.output.open('xb') as f:f.write(out)
print(json.dumps({'boot_bytes':len(out),'kernel_bytes':len(k),'ramdisk_sha256':hashlib.sha256(r).hexdigest(),'boot_sha256':hashlib.sha256(out).hexdigest(),'template_sha256':hashlib.sha256(b).hexdigest(),'dtb_bytes':len(dtb)},indent=2))
