#!/usr/bin/env python3
"""book.py LOG: picks the positions of the Atari's opening book from the NES book's analysis (Stockfish's), most likely
first, into book.txt: "chance fen move". One move for a position; in our first two moves sometimes two, taken by chance.

In the cartridge: banks 30 and 31, 13 pages each of 64 entries of four bytes: key 0, key 1, from + 64 * (key 3 & 3),
to + 64 * (key 3 >> 2 & 3); the page is key 2 modulo 26. An empty slot has from = to = 0 (never a move)."""
import os, sys
PAGES=26; SLOTS=64
def squares(fen):
    o=[0]*64; r=7; f=0
    for ch in fen.split()[0]:
        if ch=='/': r-=1; f=0
        elif ch.isdigit(): f+=int(ch)
        else: o[r*8+f]=' PNBRQK'.index(ch.upper())<<3|(64 if ch.islower() else 0); f+=1
    return o
def key(fen):
    """as BKEY in ui.s: four bytes; for squares 63..0, then eight times 0: the oldest byte goes, a mix of it comes in"""
    h=[64 if fen.split()[1]=='b' else 0,0,0,0]
    for a in squares(fen)[::-1]+[0]*8:
        t=(a+h[0])&255; t=(t<<1|t>>7)&255
        h=[h[1],h[2],h[3],t^h[1]]
    return h
sq=lambda s: ord(s[0])-97+8*(int(s[1])-1)
def slot(fen,mv):
    k=key(fen); return k[2]%PAGES,bytes([k[0],k[1],sq(mv)|(k[3]&3)<<6,sq(mv[2:])|(k[3]>>2&3)<<6])
def pack(lines):
    """pages of entries, the likeliest first; what finds its page full stays out"""
    pg=[[] for _ in range(PAGES)]; own={}; used=[]
    for l in lines:
        p,fen,mv=l.split('\t'); n,e=slot(fen,mv); k=(n,e[0],e[1],e[2]>>6,e[3]>>6); b=' '.join(fen.split()[:2])
        if own.setdefault(k,b)!=b or len(pg[n])>=SLOTS: continue   # the key of another position, or full
        pg[n].append(e); used.append((float(p),fen,mv))
    return [b''.join(x).ljust(256,b'\0') for x in pg],used
