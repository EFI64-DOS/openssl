# SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
"""Pack a static LLD image as EDOS v1, retaining all DIR64 relocations."""
import struct
import sys
from pathlib import Path

path = Path(sys.argv[1])
raw = path.read_bytes()
def get(fmt, off):
    return struct.unpack_from('<'+fmt, raw, off)[0]

pe = get('I', 60)
opt = pe+24
if raw[pe:pe+4]!=b'PE\0\0' or get('H',opt)!=0x20b or get('Q',opt+120):
    raise ValueError('expected static PE32+')
entry, base, size = get('I',opt+16), get('Q',opt+24), get('I',opt+56)
image = bytearray(size)
split = size
initialized = 0
for i in range(get('H',pe+6)):
    off = opt+get('H',pe+20)+40*i
    va, length, src = struct.unpack_from('<III',raw,off+12)
    flags = get('I',off+36)
    if flags & 0x80000000:
        split = min(split,va)
    if va+length>size or src+length>len(raw):
        raise ValueError('invalid section')
    if length:
        image[va:va+length] = raw[src:src+length]
        initialized = max(initialized,va+length)
if not entry<split<=initialized or split%4096:
    raise ValueError('invalid EDOS protection boundary')
pos, length = struct.unpack_from('<II',raw,opt+152)
end = pos+length
sites = []
while pos<end:
    page, span = struct.unpack_from('<II',image,pos)
    if span<8 or span%2 or pos+span>end:
        raise ValueError('invalid relocation block')
    for (item,) in struct.iter_unpack('<H',image[pos+8:pos+span]):
        if not item:
            continue
        if item>>12!=10:
            raise ValueError('expected DIR64')
        sites.append(page+(item&4095))
    pos += span
header = struct.pack('<4sHHQQQQIIQQ',b'EDOS',1,31,entry,initialized,size,
                     64+initialized,len(sites),1<<20,base,split)
path.write_bytes(header+image[:initialized]+struct.pack('<%dQ'%len(sites),*sorted(sites)))
