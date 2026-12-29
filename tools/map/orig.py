"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K, SRC has the offset in the file for each address, or -1. The
tape has one block of code, 0x4000 to 0xFFFF, which brings its own stack: the
ROM's loader returns to 0x5E24. Nothing is packed or scrambled in the file.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'STARQUAK.TAP')
BASE, SIZE, OFFSET = 0x4000, 49152, 7050

with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
MEM[BASE:BASE + SIZE] = DATA[OFFSET:OFFSET + SIZE]
SRC = [-1] * BASE + list(range(OFFSET, OFFSET + SIZE))
os.makedirs(OUT, exist_ok=True)
