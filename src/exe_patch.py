# EXE patch for the graphics mod: makes the game import dragon_gfx.dll instead of d3d8.dll
# python exe_patch.py <in.exe> <out.exe> [--undo]
import sys, hashlib, struct
NAME = b"dragon_gfx.dll\0"
P = [  # (offset, original, new)
 (0x233118, bytes.fromhex("bc362300"), bytes.fromhex("1c432300")),           # name RVA of the d3d8 import descriptor
 (0x23431C, b"\0"*len(NAME), NAME),                                          # new DLL name
 (0x240, struct.pack("<I",0x1931C), struct.pack("<I",0x19340)),              # .rdata VirtualSize
]
src, dst = sys.argv[1], sys.argv[2]; undo = "--undo" in sys.argv
d = bytearray(open(src,"rb").read())
print("vorher ", hashlib.sha256(d).hexdigest())
for o, a, n in P:
    frm, to = (n, a) if undo else (a, n)
    cur = bytes(d[o:o+len(frm)])
    if cur == to: print(hex(o), "schon gesetzt"); continue
    if cur != frm: sys.exit("ABBRUCH: unerwartete Bytes bei %s: %s" % (hex(o), cur.hex()))
    d[o:o+len(to)] = to
open(dst,"wb").write(d)
print("nachher", hashlib.sha256(d).hexdigest())
