"""the picture: no flicker. Alternate files are drawn on alternate lines ("venetian blinds"): the two sprites, two copies each, move 8
to the right for the second line of a pair (HMOVE at cycle 0-3) and back by a late HMOVE (cycle 71-74), so the 14 lines of a
rank are written out, cycle by cycle. Between ranks four lines look the next pieces up and draw the cursor's bars."""
def blinds():
    o=['KERN: sta WSYNC']
    for row in range(7):
        # files a c e g
        o.append('lda (pt+4),y / sta GRP1 / lda (pt),y / sta GRP0 / lda (pt+12),y / sta GRP1 / lda dco / sta COLUP0 / lda dco+2 / sta COLUP1 / ldx dco+4 / lda (pt+8),y')
        o.append('stx COLUP0 / sta GRP0 / lda dco+6 / sta COLUP1')                                      # 56
        o.append('lda #$80 / sta HMP0 / sta HMP1 / lda #0 / sta HMBL / lda (pt+6),y / nop')                # 76
        # files b d f h
        o.append('sta HMOVE / sta GRP1 / lda (pt+2),y / sta GRP0 / lda (pt+14),y / sta GRP1 / lda dco+1 / sta COLUP0 / lda dco+3 / sta COLUP1 / ldx dco+5 / lda (pt+10),y / nop / nop')
        o.append('stx COLUP0 / sta GRP0 / lda dco+7 / sta COLUP1')                                      # 58
        o.append('lda #0 / sta HMP0 / sta HMP1 / lda #$80 / sta HMBL / sta HMOVE / dey')                 # 76
    return '\n'.join(o)
def gap(v):
    """v=0: White at the bottom"""
    t='bw'[v==0]; pc=lambda c: f'ldy bd+{7-c if v else c},x / lda GL,y / sta pt+{2*c} / lda CL,y / sta dco+{c}'
    return f'''GAP{t}: lda #0 / sta GRP1 / sta GRP0 / ldx base
 {pc(0)} / {pc(1)} / {pc(2)} / sta WSYNC
 lda eb / sta ENAM0 / lda #$1E / sta COLUP0 / lda #$30 / sta NUSIZ0
 {pc(3)} / {pc(4)}
 cpx #64 / bcs gx{t} / lda #0 / cpx crb / bne gc{t} / lda #2
gc{t}: sta eb / sta WSYNC
 lda pf / sta ENABL / eor #$FE / sta PF2 / sta pf / lda eb / sta ENAM0
 {pc(5)} / {pc(6)} / ldy #$32 / lda #0 / sta ENAM0 / sty NUSIZ0 / sta WSYNC
 {pc(7)}
 cpx crb / bne gd{t} / ldy cc / lda pt,y / adc #55 / sta pt,y
gd{t}: cpx hrb / bne ge{t} / ldy hc / lda hcol / sta dco,y
ge{t}: txa / {'clc / adc #8' if v else 'sec / sbc #8'} / sta base / ldy #6 / jmp KERN
gx{t}: sta WSYNC / jmp G_BX'''
PIECES='''
........|........|...#....|...##...|........|...##...|...##...
........|...##...|..###...|..##.#..|.#.##.#.|.#.##.#.|..####..
........|..####..|.##.##..|..#.##..|.######.|.######.|...##...
........|...##...|.######.|..####..|..####..|..####..|.######.
........|...##...|.#..###.|...##...|..####..|...##...|.######.
........|..####..|...###..|..####..|..####..|..####..|..####..
........|.######.|.######.|.######.|.######.|.######.|.######.'''.strip().split('\n')
def glyphs():
    r=[l.split('|') for l in PIECES]; b=lambda s:int(s.replace('.','0').replace('#','1'),2)
    return [(b(r[6-y][p]) if p<7 else 0x18*(y in(2,3)))|f for f in (0,0x81) for p in range(8) for y in range(7)]
FONT=dict(C='.##. #..# #... #... #... #... #... #..# .##.',H='#..# #..# #..# #..# #### #..# #..# #..# #..#',E='#### #... #... #... ###. #... #... #... ####',
 K='#..# #..# #.#. #.#. ##.. #.#. #.#. #..# #..#',M='#...# ##.## ##.## #.#.# #.#.# #...# #...# #...# #...#',A='.##. #..# #..# #..# #### #..# #..# #..# #..#',
 T='### .#. .#. .#. .#. .#. .#. .#. .#.',S='.### #... #... #... .##. ...# ...# ...# ###.',L='#... #... #... #... #... #... #... #... ####',
 Y='#.# #.# #.# #.# .#. .#. .#. .#. .#.',O='.##. #..# #..# #..# #..# #..# #..# #..# .##.',U='#..# #..# #..# #..# #..# #..# #..# #..# .##.',
 W='#...# #...# #...# #...# #.#.# #.#.# ##.## ##.## #...#',I='### .#. .#. .#. .#. .#. .#. .#. ###',N='#..# ##.# ##.# ##.# #.## #.## #.## #..# #..#',
 G='.##. #..# #... #... #.## #..# #..# #..# .##.',D='###. #..# #..# #..# #..# #..# #..# #..# ###.',R='###. #..# #..# #..# ###. #.#. #.#. #..# #..#')
FONT[' ']=' '.join(['..']*9)
def text(s):
    """48 x 9: six columns of nine bytes, from the bottom"""
    rows=['.'.join(FONT[c].split()[y] for c in s) for y in range(9)]; w=len(rows[0]); assert w<=48,(s,w); l=(48-w)//2
    rows=[('.'*l+r).ljust(48,'.') for r in rows]
    return [int(rows[8-y][8*c:8*c+8].replace('.','0').replace('#','1'),2) for c in range(6) for y in range(9)]
MSG=['','CHECK','ILLEGAL','CHECKMATE','STALEMATE','YOU WIN','I WIN','DRAW']
