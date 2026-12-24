#!/usr/bin/env python3
"""Builds the cartridge: chess.df (128 KB, DF banks) and chess.sym."""
import os,sys
os.chdir(os.path.dirname(os.path.abspath(__file__)))
from a65 import Asm
L=open('tables.txt').read().split('\n'); T=list(map(int,L[0].split())); PH=[list(map(int,l.split())) for l in L[1:6]]; RFP,FUT1,FUT2,DELTA=map(int,L[6].split())
import re, kernel
a=Asm(); S=a.sym; emit=a
# ---------------------------------------------------------------- memory: all 128 bytes
S.update(bd=0x80,side=0xc0,ply=0xc1,slo=0xc2,shi=0xc3,castle=0xc4,ks=0xc5,phase=0xc7,setw=0xc8,setb=0xc9,passm=0xca,rookm=0xcc,ticks=0xce,
 FR=0xcf,TO=0xd7,CAP=0xdf,ST=0xe7,AL=0xec,T0=0xf4,V=0xfb,INTIM=0x284,TIM1024T=0x297)
S.update(thr=0xf4,bk=0xf5,bf=0xf6,bt=0xf7,lk=0xf8,cf=0xf9,ck=0xfa,ci=0xfb)      # capture scan
S.update(ptr=0xf4,pc=0xf6,sg=0xf7,cp=0xf8,sq2=0xf9,sq1=0xfa)                     # make, unmake
S.update(nd=0xf5,chk=0xfb,ev=0xf7,be=0xf8,e0=0xf9,e1=0xfa)                       # search
S.update(bq=0xf8,m2=0xfa,m3=0xfb)                                               # book
S.update(rs=0xf7,by=0xf8,kq=0xf9,dr=0xfa,dc=0xfb)                                # logic
S.update(VSYNC=0,VBLANK=1,WSYNC=2,NUSIZ0=4,NUSIZ1=5,COLUP0=6,COLUP1=7,COLUPF=8,COLUBK=9,CTRLPF=10,PF0=13,PF1=14,PF2=15,RESP0=16,GRP0=27,GRP1=28,ENAM0=29,HMP0=32,HMOVE=42,
 INPT4=12,SWCHA=0x280,SWCHB=0x282,TIM64T=0x296,LIMIT=190,LIMITA=105,SOFTT=25,XL=5)
# the console's variables: not those of ply 0 (cf, d7, df, e7)
S.update(rk=0xd0,cur=0xd1,sel=0xd2,hl=0xd3,fr=0xd4,joy=0xd5,hum=0xd6,fire=0xd8,msg=0xd9,tmp=0xdb,t2=0xdd,co=0xf0,mode=0xf7)
# while the picture is drawn
S.update(base=0xd0,pf=0xda,eb=0xdb,crb=0xdc,hrb=0xde,dco=0xdf,pt=0xe8,cc=0xf8,hc=0xf9,row=0xfa,hcol=0xfb,hf=0xce,ENAM1=30,ENABL=31,HMP1=33,HMM0=34,HMBL=36,VDELP0=37,VDELP1=38)
S.update(XP0=49,XCUR=50,XBL=106,XTX=61,LASTW=0x9E,LASTB=0x3C,LIGHT=0xC8,DARK=0xC4,OVER=32)
S.update(wmax=0xcf,wmin=0xd7,bmax=0xdf,bmin=0xe7,tph=0xf4,trk=0xf5,six=0xf6)
PST0,NC=0,8; CBK=[5,6,7,8,9,10,14,15]; DBK=[22,23,24,25,26,27,28,29]; MBK=[16,17,18,19,20,21]; NM=len(MBK); SB=11; LB=12; UB=13
DF=[1,1,-1,-1,0,0,1,-1];DR=[1,-1,1,-1,1,-1,0,0]; KF=[1,2,2,1,-1,-2,-2,-1];KR=[2,1,-1,-2,-2,-1,1,2]
def tgt(s,df,dr):
    f,r=(s&7)+df,(s>>3)+dr
    return r*8+f if 0<=f<8 and 0<=r<8 else None
def ray(s,d):
    o=[]; t=tgt(s,DF[d],DR[d])
    while t is not None: o.append(t); t=tgt(t,DF[d],DR[d])
    return o
# ---------------------------------------------------------------- gates: the same bytes at the same place in both banks
GP=[('G_SCORE',None,'SCORE0'),('G_SUM',None,'SUMUP0'),('G_SDONE',SB,'DESCEND'),('G_AFTER',SB,'AFTER'),('G_SUMRET',UB,'SUMRET'),('G_RESET',UB,'RESET')]
GX=[(f'G_M{i}',MBK[i],f'ms_{i}') for i in range(NM)]+[('G_MOBR',SB,'MOBR'),('G_BK0',30,'BK0'),('G_BK1',31,'BK1'),('G_THK',UB,'START2'),('G_MAKE',LB,'MAKE'),('G_UNMAKE',LB,'UNMAKE')]+[(f'G_C{i}',CBK[i],f'csw_{i}') for i in range(NC)]+[(f'G_D{i}',DBK[i],f'csb_{i}') for i in range(NC)]+[('G_CGOT',SB,'CAPGOT'),('G_DESC',SB,'DESCEND'),('G_REDESC',SB,'REDESC'),('G_CHK',LB,'CHKONLY'),('G_QUIET',LB,'QUIET'),
 ('G_QGOT',SB,'QGOT'),('G_KILLOK',LB,'KILLOK'),('G_KRET',SB,'KRET'),('G_GO',SB,'GO'),('G_FIN',UB,'FIN'),('G_ATT',LB,'ROOTCHK'),('G_ATTRET',UB,'ATTRET'),('G_VMOVE',LB,'VMOVE'),('G_VRET',UB,'VRET'),('G_UILEG',UB,'UILEG'),('G_UIILL',UB,'UIILL'),('G_BX',SB,'BOARDX'),('G_FR',UB,'FRAME')]
def gate(g):
    n,b,t=g; a.free|={n,t}
    return f'{n}: ldy phase / lda $FFC0,y / jmp {t}' if b is None else f'{n}: bit $FFC0+{b} / jmp {t}'
size=lambda gs:sum(9 if g[1] is None else 6 for g in gs)
PG=0xffbc-size(GP); XG=PG-size(GX)
def gates(p): 
    if not p: a(f'.org {XG}'); [a(gate(g)) for g in GX]
    a(f'.org {PG}'); [a(gate(g)) for g in GP]
    a('.org $FFFA'); a.data([0]*0); a.b[a.cur].append(['P',['G_RESET']*3,0]) if 0 else a.b[a.cur].extend([['P',['G_RESET'],h] for _ in range(3) for h in (0,1)])
# ---------------------------------------------------------------- banks 0-4: tables of a phase, make, unmake
PCODE=r'''
; score += or -= (bit 6 of sg) what the move changed
SCORE@: lda side / eor #$40 / sta sg / ldx ply / lda FR,x / and #$3F / sta sq2 / lda TO,x / and #$3F / sta sq1 / tay / lda bd,y / and #$F8 / sta pc
 lda TO,x / asl / bpl scn@ / bcc scp@
scn@: jmp MV@
mvr@: ldx ply / lda TO,x / bpl scc@ / cmp #$C0 / bcs scr@
 eor #$88 / tay / lda #$08 / bne scv@
scr@: lda pc / and #$10 / beq scz@ / jsr RKSQ@ / lda sq1 / ldy sq2 / sta sq2 / sty sq1 / lda #$E0 / eor side / sta pc / jmp MV@
scp@: lda #$E8 / eor side / sta pc / ldy sq1 / jsr ADDV@ / lda sg / eor #$40 / sta sg / lda #$C8 / eor side / sta pc / ldy sq2 / jsr ADDV@ / lda sg / eor #$40 / sta sg / ldx ply
scc@: lda TO,x / and #$3F / tay / lda CAP,x / and #$38 / beq scz@
scv@: ora #$80 / ora side / sta pc / jsr ADDV@
scz@: jmp G_SDONE
RKSQ@: lda TO,x / and #$3F / tay / and #4 / beq rk1@ / iny / sty sq1 / dey / dey / sty sq2 / rts
rk1@: dey / dey / sty sq1 / iny / iny / iny / sty sq2 / rts
; pc from sq2 to sq1
MV@: lda pc / and #$38 / cmp #$08 / beq mvs@ / cmp #$20 / beq mvs@
 jsr PTR@ / bit sg / bvc mv1@ / lda sq1 / ldy sq2 / sta sq2 / sty sq1
mv1@: lda sq2 / bit pc / bvc mv2@ / eor #$38
mv2@: tay / lda (ptr),y / sta sq2 / lda sq1 / bit pc / bvc mv3@ / eor #$38
mv3@: tay / lda (ptr),y / sec / sbc sq2 / bcs mv5@ / clc / adc slo / sta slo / bcs mv4@ / dec shi / bcc mv4@
mv5@: jsr addp@
mv4@: jmp mvr@
mvs@: ldy sq1 / jsr ADDV@ / lda sg / eor #$40 / sta sg / ldy sq2 / jsr ADDV@ / lda sg / eor #$40 / sta sg / jmp mvr@
; add or subtract the value of pc on square y
ADDV@: jsr PTR@ / bvc ad1@ / tya / eor #$38 / tay
ad1@: lda (ptr),y / sta ptr / lda pc / and #$38 / cmp #$08 / beq adp@ / cmp #$20 / beq adr@ / cmp #$18 / beq adb@
ad0@: lda ptr
ada@: bit sg / bvs subp@
addp@: clc / adc slo / sta slo / bcc ad2@ / inc shi
ad2@: rts
subp@: sta ptr / lda slo / sec / sbc ptr / sta slo / bcs ad2@ / dec shi / rts
adb@: lda setw / bit pc / bvc ad3@ / lda setb
ad3@: asl / bcc ad0@ / lda #XPAIR@ / bcs adx@+1-1
adp@: sty ptr+1 / tya / and #7 / tay / lda BITT@,y / bit pc / bvs ad4@ / and passm / bvc ad5@
ad4@: and passm+1
ad5@: beq ad0@ / lda ptr+1 / lsr / lsr / lsr / tay / lda XRANK@,y
adx@: clc / adc ptr / jmp ada@
adr@: tya / and #7 / tay / lda BITT@,y / ldy #0 / bit pc / bvc ad6@ / iny
ad6@: sta ptr+1 / and rookm,y / beq ad0@ / tya / eor #1 / tay / lda rookm,y / and ptr+1 / beq ad7@ / lda #XROOK9@ / jmp adx@
ad7@: lda #XROOK8@ / jmp adx@
; the table of pc: ptr; the colour in V; keeps y
PTR@: lda pc / and #$38 / lsr / lsr / lsr / bit pc / bvs pt1@ / clc / adc setw / jmp pt2@
pt1@: clc / adc setb
pt2@: and #$3F / tax / dex / txa / lsr / lsr / ora #$F0 / sta ptr+1 / txa / lsr / ror / ror / and #$C0 / sta ptr / bit pc / rts
SUMUP@: ldy #63 / sty sq2 / lda #0 / sta sg / sta slo / sta shi
su1@: ldy sq2 / lda bd,y / bpl su2@ / and #$F8 / sta pc / and #$40 / sta sg / jsr ADDV@
su2@: dec sq2 / bpl su1@ / jmp G_SUMRET
'''
from math import *
for b in range(5):
    a.bank(PST0+b); base=0xf000
    code=PCODE.replace('adx@+1-1','adx@').replace('@',str(b))
    S.update({f'XPAIR{b}':PH[b][10],f'XROOK8{b}':PH[b][8],f'XROOK9{b}':PH[b][9]})
    for k in range(9): a.data(T[(b*9+k)*384:(b*9+k+1)*384])
    a(code)
    a(f'BITT{b}:'); a.data([1<<i for i in range(7)]); a(f'XRANK{b}:'); a.data([128]+PH[b][1:7])   # no pawn on ranks 1 and 8: those entries are shared with the tables around
    a.data([0])
    gates(True)
# ---------------------------------------------------------------- banks 5-10: the best capture, unrolled for every square
CSLOW=r'''
better@: sty cf
be1@: tya / clc / adc STP@,x / tay / lda bd,y / bpl be1@ / jsr cand@ / ldy cf / rts
cand@: lda bd,y / and #$38 / sta ck / ldx cf / lda bd,x / lsr / lsr / lsr / and #7 / eor #7 / ora ck
candk@: sta ck / ldx ply / cmp lk / beq ceq@ / bcs cno@
; the first capture found leaves thr alone; a second one sets bit 7 of bf ("there is more") and only then the bar goes up
cbest@: ldx bk / beq cfst@ / cmp bk / bcc clos@ / beq cbe@
cacc@: lda ck / sta bk / and #$38 / ora #$C0 / sta thr / lda cf / ora #$80 / sta bf / sty bt
cno@: rts
cfst@: sta bk / lda cf / sta bf / sty bt / rts
clos@: lda bf / bmi cno@ / ora #$80 / sta bf / lda bk / and #$38 / ora #$C0 / sta thr / rts
ceq@: lda FR,x / cmp cf / beq ceq2@ / bcs cno@
ceq3@: lda ck / jmp cbest@
ceq2@: tya / cmp TO,x / beq cno@ / bcc cno@ / bcs ceq3@
cbe@: lda bf / and #$3F / cmp cf / beq cbt@ / bcs cacc@ / bcc clos@
cbt@: cpy bt / bcc cacc@ / bcs clos@
ppush@: sty cf / txa / tay / lda #$36 / jmp candk@
slowl@: sty cf
sl1@: lda LST@,x / bmi cno@ / stx ci / tay / lda bd,y / eor side / cmp thr / bcc sl2@ / jsr cand@
sl2@: ldx ci / inx / jmp sl1@
'''
EPC=r'''
cs_0: ldx ply / beq eproot / lda FR-1,x / and #$40 / beq noep / lda FR-1,x / and #$3F / clc / adc TO-1,x / lsr / tay / jmp ep1
eproot: lda bd+24 / and #7 / asl / asl / asl / sta ci / lda bd+25 / and #7 / ora ci / sta ci     ; the opponent's last move
 lda bd+26 / and #7 / asl / asl / asl / sta cf / lda bd+27 / and #7 / ora cf / tay / eor ci / cmp #16 / bne noep
 lda bd,y / and #$38 / cmp #8 / bne noep / tya / clc / adc ci / lsr / tay
ep1: lda thr / cmp #$C9 / bcs noep / lda #0 / bit side / bvs ep2 / tya / sec / sbc #8 / bne ep3
ep2: tya / clc / adc #8
ep3: sta ci / and #7 / beq ep4 / ldx ci / dex / jsr eptry
ep4: lda ci / and #7 / cmp #7 / beq noep / ldx ci / inx / jsr eptry
noep: jmp sq_0
eptry: lda bd,x / and #$F8 / eor side / cmp #$88 / bne epn / stx cf / lda #$0E / jmp candk0
epn: rts
'''
# one copy of the scan for each side to move: nothing is looked up or corrected for the colour in the inner loops
def scan(b,sqs,last,col):
    q=str(b)+col; lst=[]
    def a(t):
        t=re.sub(r'\b([a-z]+\d*)_(\d+)\b',lambda m:m[1]+col+'_'+m[2],t)
        t=re.sub(r'\b(eproot|ep1|ep2|ep3|ep4|noep|eptry|epn)\b',lambda m:m[1]+col,t); t=re.sub(r'\bcandk0\b','candk0'+col,t)
        if col=='w': t=t.replace('eor side / ','')
        else:
            t=re.sub(r'eor side / cmp #\$C0 / bcs (r\w*) / cmp #\$90 /',r'cmp #$C0 / bcc \1 / cmp #$D0 /',t).replace('eor side','eor #$40')
            t=re.sub(r'^(np\w*: cmp) #\$98',r'\1 #$D8',t)
            t=re.sub(r'(nn\w*: cmp) #\$B0(.*)cmp #\$A0(.*)cmp #\$A8',r'\1 #$F0\2cmp #$E0\3cmp #$E8',t)
            t=t.replace('jmp G_C%d'%(b+1),'jmp G_D%d'%(b+1))
        emit(t)
    def add(l): i=len(lst); lst.extend(l+[0x80]); return i
    if b==0: a(EPC)
    else: a(f'cs_{b}:')
    a(CSLOW.replace('@',q)); 
    if b: a(f'.org {0xf000}') if 0 else None
    groups=[sqs[i:i+4] for i in range(0,len(sqs),4)]
    for g in groups:
        for s in g: a(f'sq_{s}: lda bd+{s} / bmi o_{s}\nr_{s}:')
        n=g[-1]+1
        a(f'jmp sq_{n}' if n<=sqs[-1] else f'jmp G_C{b+1}' if not last else 'jmp G_CGOT')
        for s in g:
            a(f'o_{s}: eor side / cmp #$C0 / bcs r_{s} / cmp #$90 / bcs np_{s}')
            r=s>>3
            if 1<=r<=6:
                for c,u in ((0,1),(1,-1)):
                    if c!=(col=='b'): continue
                    ts=[t for t in (tgt(s,-1,u),tgt(s,1,u)) if t is not None]
                    if r==(6 if c==0 else 1):
                        a(f'lda bd+{s+8*u} / bmi pp_{s} / ldy #{s} / ldx #{s+8*u} / jsr ppush{q}\npp_{s}:')
                    for t in ts: a(f'lda bd+{t} / eor side / cmp thr / bcs ps{c}_{s}')
                    a(f'jmp r_{s}\nps{c}_{s}: ldx #{add(ts)} / ldy #{s} / jsr slowl{q} / jmp r_{s}')
            a(f'np_{s}: cmp #$98 / bcs nn_{s}')
            for nm,(FX,RX) in (('n',(KF,KR)),('k',(DF,DR))):
                ts=[t for t in (tgt(s,x,y) for x,y in zip(FX,RX)) if t is not None]
                if nm=='k': a(f'nk_{s}:')
                for t in ts: a(f'lda bd+{t} / eor side / cmp thr / bcs {nm}s_{s}')
                a(f'jmp r_{s}\n{nm}s_{s}: ldx #{add(ts)} / ldy #{s} / jsr slowl{q} / jmp r_{s}')
                if nm=='n': a(f'nn_{s}: cmp #$B0 / bcs nk_{s} / ldy #{s} / cmp #$A0 / bcc bi_{s} / cmp #$A8 / bcc rx_{s}\nbi_{s}:'); slide(a,s,range(4),q); a(f'lda bd+{s} / and #$28 / cmp #$28 / bne bx_{s}\nrx_{s}:'); slide(a,s,range(4,8),q); a(f'bx_{s}: jmp r_{s}')
    emit(f'STP{q}:'); emit.data([9,-7,7,-9,8,-8,1,-1]); emit(f'LST{q}:'); emit.data(lst); assert len(lst)<=256
def slide(a,s,ds,q):
    for d in ds:
        r=ray(s,d)
        if not r: continue
        for t in r[:-1]: a(f'lda bd+{t} / bmi h{d}_{s}')
        a(f'lda bd+{r[-1]} / bpl e{d}_{s}\nh{d}_{s}: eor side / cmp thr / bcc e{d}_{s} / ldx #{d} / jsr better{q}\ne{d}_{s}:')
cuts=[0,9,17,24,31,38,45,53,64]
for col,BK in (('w',CBK),('b',DBK)):
  for b in range(NC):
    emit.bank(BK[b]); scan(b,list(range(cuts[b],cuts[b+1])),b==NC-1,col); gates(False)
  for b in range(1,NC):  # the entry jumps over the slow routines
    it=emit.b[BK[b]]; i=next(i for i,x in enumerate(it) if x[0]=='L' and x[1]==f'cs{col}_{b}'); it.insert(i+1,['I','jmp',f'sq{col}_{cuts[b]}',False])
# ---------------------------------------------------------------- banks 16-21: one sweep of the board, unrolled:
# open squares of bishops, rooks and queens (x: White's less Black's), and of the lines into each king
def lines(s,ds,p):
    for d in ds:
        r=ray(s,d)
        for t in r: a(f'lda bd+{t} / bmi {p}{d}_{s} / inx')
        if r: a(f'{p}{d}_{s}:')
S.update(tot=0xf4,half=0xf6,ko=0xf5,ka=0xf8,qw=0xfa,qb=0xfb)
mcut=[0,11,21,32,42,53,64]
for b in range(NM):
    a.bank(MBK[b]); sq=range(mcut[b],mcut[b+1]); a(f'ms_{b}:')
    if b==0: a('ldx #0 / stx qw / stx qb')
    for s in sq: a(f'lda bd+{s} / bmi mo_{s}\nmr_{s}:')
    if b<NM-1: a(f'jmp G_M{b+1}')
    else: a('''ldy phase / cpy #3 / bcs mf3
 stx tot / lda ko / ldy qb / beq mf1 / lda ka / asl / adc ka
mf1: eor #$FF / sec / adc tot / sta tot / lda ko+1 / ldy qw / beq mf2 / lda ka+1 / asl / adc ka+1
mf2: clc / adc tot / tax
mf3: txa / cmp #$80 / ror / sta half / jmp G_MOBR''')
    for s in sq:
        a(f'''mo_{s}: and #$38 / cmp #$18 / bcc mr_{s} / cmp #$30 / beq mk_{s} / tay / bit bd+{s} / bvc mw_{s} / txa / eor #$FF / tax
mw_{s}: cpy #$18 / beq md_{s}'''); lines(s,range(4,8),'u')
        a(f'cpy #$20 / beq mf_{s} / bit bd+{s} / bvs mq_{s} / sty qw / bvc md_{s}\nmq_{s}: sty qb\nmd_{s}:'); lines(s,range(4),'u')
        a(f'''mf_{s}: bit bd+{s} / bvc mj_{s} / txa / eor #$FF / tax
mj_{s}: jmp mr_{s}
mk_{s}: lda phase / cmp #3 / bcs mj_{s} / stx tot / ldx #0 / ldy #0 / bit bd+{s} / bvc ml_{s} / iny\nml_{s}:'''); lines(s,range(4,8),'v')
        a('stx ko,y'); lines(s,range(4),'v'); a(f'stx ka,y / ldx tot / jmp mr_{s}')
    gates(False)
# ---------------------------------------------------------------- bank 11: the search
a.bank(SB); a(open('search.s').read())
a('RFPT:'); a.data([0,RFP,2*RFP]); a('FUTT:'); a.data([0,FUT1,FUT2]); a('TEMPO:'); a.data([p[13] for p in PH]); a('P8:'); a.data([i*5 for i in range(5)])
a('PVD:'); a.data([p[14+w]//2+DELTA for p in PH for w in range(5)])
RK=[0,1,2,2,3,4,5]; a('SEET:'); a.data([int(0<(k>>3)<6 and 0<7-(k&7)<6 and RK[7-(k&7)]>RK[k>>3]) for k in range(64)]); 
a(open('msg.s').read()); A=lambda: a.b[a.cur].append(['A'])
a('MCO:'); a.data([0,0x0E,0x0E]+[0x1E]*5)
a('MLO:'); a.ptrs([f'MS{max(i,1)}' for i in range(8)],0); a('MHI:'); a.ptrs([f'MS{max(i,1)}' for i in range(8)],1); A()
for i in range(1,8):
    if i==5: A()                         # four of 55 bytes to a page; the pointers are to the byte before
    a(f'MS{i}:'); a.data([0]+kernel.text(kernel.MSG[i]))
gates(False)
# ---------------------------------------------------------------- bank 12: checks, legality, quiet moves
a.bank(LB); NX=[]
for d in range(16):
    for s in range(64):
        t=tgt(s,*((DF[d],DR[d]) if d<8 else (KF[d-8],KR[d-8]))); NX.append(255 if t is None else t)
a.data(NX); D=[255]*256
for d in range(8):
    for k in range(1,8): D[(k*(DR[d]*16+DF[d]))&255]=d
    D[(KR[d]*16+KF[d])&255]=8+d
a('DIR:'); a.data(D); a('X88:'); a.data([s+(s&56) for s in range(64)])
a('PL:'); a.data([(d&3)<<6 for d in range(16)]); a('PH:'); a.data([0xf0+(d>>2) for d in range(16)])
a('DST:'); a.data([0,0,8,0,4,0,0]); a('DEN:'); a.data([0,0,16,4,8,8,8]); a('CMT:'); cm=[255]*64
for q,m in {0:2,4:3,7:1,56:0x80,60:0x84,63:4}.items(): cm[q]=255^m
a.data(cm); a(open('logic.s').read()); a(open('make.s').read()); gates(False)
# ---------------------------------------------------------------- banks 30, 31: the opening book (see book.py)
import book
pages,_=book.pack(open('book.txt').read().split('\n')[:-1]); S.update(hk=0xf4)
for b in range(2):
    a.bank(30+b)
    for p in pages[b*13:b*13+13]: a.data(p)
    a('''BK@: ora #$F0 / sta bq+1 / ldy #0 / sty bq / lda hk+3 / lsr / ror / ror / and #$C0 / sta m2 / lda hk+3 / asl / asl / asl / asl / and #$C0 / sta m3
bl@: lda (bq),y / cmp hk / bne bn@ / iny / lda (bq),y / cmp hk+1 / bne bn@
 iny / lda (bq),y / eor m2 / cmp #64 / bcs bn@ / sta bf / iny / lda (bq),y / eor m3 / cmp #64 / bcs bn@ / cmp bf / beq bn@
 sta co+2 / lda bf / sta co+1 / lsr co / bcs bd@          ; a second move for the position: half the time
bn@: tya / and #$FC / clc / adc #4 / tay / bne bl@
bd@: lda co+1 / cmp co+2 / beq bx@ / sta bf / lda co+2 / sta bt / jmp G_VMOVE
bx@: jmp G_THK'''.replace('@',str(b)))
    gates(False)
# ---------------------------------------------------------------- bank 13: set-up and the console
a.bank(UB); a(open('ui.s').read().replace('@KERNEL@',kernel.gap(0)+'\n'+kernel.gap(1)+'\n'+kernel.blinds()))
A=lambda: a.b[UB].append(['A'])
A(); a('GL:'); a.data([(x>>3&7)*7 if x&128 and x>>3&7<7 else 49 if 8<=x<24 else 0 for x in range(256)])
a('CL:'); a.data([S['LASTB'] if 8<=x<16 else S['LASTW'] if 16<=x<24 else 0x1E if not x&128 else 0 if x&64 else 0x0E for x in range(256)])
a('GLY:'); a.data(kernel.glyphs())
gates(False)
rom=bytearray(a.build()); rom[-8:-4]=b'DFDF'   # how emulators know the bank switching
open('chess.df','wb').write(rom)
open('chess.sym','w').write(''.join(f'{k} {v:x} {a.lab[k][1] if k in a.lab else -1}\n' for k,v in S.items()))
print('bytes used per bank',a.used)
