"""A small 6502 assembler for a 128 KB DF cartridge (32 banks of 4 KB at $F000). Branches out of range become
inverse branch + JMP. A jump to a label of another bank is an error: that must go through a gate."""
import re
M={}
def op(n,**k):
    for m,c in k.items(): M[n,m]=c
for n,b in dict(ora=0,**{'and':0x20},eor=0x40,adc=0x60,sta=0x80,lda=0xa0,cmp=0xc0,sbc=0xe0).items():
    op(n,ix=b+1,zp=b+5,ab=b+13,iy=b+0x11,zx=b+0x15,ay=b+0x19,ax=b+0x1d)
    if n!='sta': op(n,im=b+9)
for n,b in dict(asl=0,rol=0x20,lsr=0x40,ror=0x60).items(): op(n,ac=b+10,zp=b+6,ab=b+14,zx=b+0x16,ax=b+0x1e)
for n,b in dict(dec=0xc0,inc=0xe0).items(): op(n,zp=b+6,ab=b+14,zx=b+0x16,ax=b+0x1e)
op('ldx',im=0xa2,zp=0xa6,zy=0xb6,ab=0xae,ay=0xbe); op('ldy',im=0xa0,zp=0xa4,zx=0xb4,ab=0xac,ax=0xbc)
op('stx',zp=0x86,zy=0x96,ab=0x8e); op('sty',zp=0x84,zx=0x94,ab=0x8c); op('bit',zp=0x24,ab=0x2c)
op('cpx',im=0xe0,zp=0xe4,ab=0xec); op('cpy',im=0xc0,zp=0xc4,ab=0xcc); op('jmp',ab=0x4c,ind=0x6c); op('jsr',ab=0x20)
IMP=dict(brk=0,php=8,plp=0x28,pha=0x48,pla=0x68,rts=0x60,rti=0x40,clc=0x18,sec=0x38,cli=0x58,sei=0x78,clv=0xb8,cld=0xd8,sed=0xf8,
 tax=0xaa,tay=0xa8,txa=0x8a,tya=0x98,tsx=0xba,txs=0x9a,inx=0xe8,iny=0xc8,dex=0xca,dey=0x88,nop=0xea)
BR=dict(bpl=0x10,bmi=0x30,bvc=0x50,bvs=0x70,bcc=0x90,bcs=0xb0,bne=0xd0,beq=0xf0)
LEN=dict(im=2,zp=2,zx=2,zy=2,ix=2,iy=2,ab=3,ax=3,ay=3,ind=3,ac=1)
class Asm:
    def __init__(s): s.b=[[] for _ in range(32)]; s.sym={}; s.lab={}; s.cur=0; s.free=set()
    def bank(s,n): s.cur=n
    def __call__(s,text):
        for line in text.split('\n'):
            line=line.split(';')[0]
            for part in line.split(' / '):
                part=part.strip()
                while True:
                    m=re.match(r'([A-Za-z_]\w*):\s*(.*)$',part)
                    if not m: break
                    s.b[s.cur].append(['L',m[1]]); part=m[2].strip()
                if not part: continue
                if part.startswith('.byte'): s.data([int(x.replace('$','0x'),0) for x in part[5:].split(',')]); continue
                if part.startswith('.org'): s.b[s.cur].append(['O',int(eval(part[4:].replace('$','0x')))]); continue
                w=part.split(None,1); s.b[s.cur].append(['I',w[0],w[1].strip() if len(w)>1 else '',False])
    def data(s,b): s.b[s.cur].append(['D',bytes(x&255 for x in b)])
    def ptrs(s,labels,hi): s.b[s.cur].append(['P',labels,hi])
    def ev(s,e,final):
        e=re.sub(r'\$([0-9A-Fa-f]+)',r'0x\1',e); hi=None
        if e[0] in '<>': hi=e[0]; e=e[1:]
        try: v=eval(e,{'__builtins__':{}},s.sym)
        except NameError:
            if final: raise
            v=0xf000
        return v if hi is None else (v&255 if hi=='<' else v>>8&255)
    def mode(s,n,a,final):
        if a=='' : return ('ac',0) if (n,'ac') in M else ('imp',0)
        if a=='a': return 'ac',0
        if a[0]=='#': return 'im',s.ev(a[1:],final)&255
        if a[0]=='(' :
            if a.endswith('),y'): return 'iy',s.ev(a[1:-3],final)
            if a.endswith(',x)'): return 'ix',s.ev(a[1:-3],final)
            if a.endswith(')') and n=='jmp': return 'ind',s.ev(a[1:-1],final)
        x=''
        if a[-2:] in (',x',',y'): x=a[-1]; a=a[:-2]
        v=s.ev(a,final); z=('z'+(x or 'p')); 
        if 0<=v<256 and (n,z) in M: return z,v
        return 'a'+(x or 'b'),v
    def build(s):
        for it in range(60):
            chg=False; new={}; over={}
            for bk,items in enumerate(s.b):
                pc=0xf000
                for i in items:
                    if i[0]=='L':
                        if i[1] in new and i[1] not in s.free: raise Exception('twice '+i[1])
                        new[i[1]]=(pc,bk)
                    elif i[0]=='A':
                        if pc&255: pc=(pc|255)+1
                    elif i[0]=='O':
                        if pc>i[1]: over[bk]=pc-i[1]
                        pc=i[1]
                    elif i[0]=='D': pc+=len(i[1])
                    elif i[0]=='P': pc+=len(i[1])
                    else:
                        n=i[1]
                        if n in BR:
                            t=s.sym.get(i[2]) 
                            if t is not None and not i[3] and not -128<=t-(pc+2)<=127 and it>0: i[3]=True; chg=True
                            pc+=5 if i[3] else 2
                        elif i[2]=='' and n in IMP: pc+=1
                        else: pc+=LEN[s.mode(n,i[2],False)[0]]
            if new!=s.lab: chg=True
            s.lab=new; s.sym.update({k:v[0] for k,v in new.items()})
            if not chg: break
        else: raise Exception('does not settle')
        if over: raise Exception(f'too long, by bank: {over}')
        rom=bytearray(b'\xff'*131072); s.used=[]
        for bk,items in enumerate(s.b):
            o=bytearray(b'\xff'*4096); pc=0xf000; n=0
            def put(*bs):
                nonlocal pc,n
                for x in bs: o[pc-0xf000]=x&255; pc+=1; n+=1
            for i in items:
                if i[0]=='O': pc=i[1]
                elif i[0]=='A': pc=(pc+255)&~255
                elif i[0]=='D': put(*i[1])
                elif i[0]=='P': put(*[(s.sym[l]>>8 if i[2] else s.sym[l]) for l in i[1]])
                elif i[0]=='I':
                    m,a=i[1],i[2]
                    if m in BR:
                        t=s.sym[a]
                        if s.lab[a][1]!=bk and a not in s.free: raise Exception(f'branch to other bank {a}')
                        if i[3]: put(BR[m]^0x20,3,0x4c,t,t>>8)
                        else:
                            d=t-(pc+2); assert -128<=d<=127,(m,a); put(BR[m],d)
                    elif a=='' and m in IMP: put(IMP[m])
                    else:
                        md,v=s.mode(m,a,True)
                        if (m,md) not in M: raise Exception(f'no such mode {m} {a} {md}')
                        if m in('jmp','jsr') and a in s.lab and s.lab[a][1]!=bk and a not in s.free: raise Exception(f'{m} {a} from bank {bk}')
                        put(M[m,md],*([v] if LEN[md]==2 else [v,v>>8] if LEN[md]==3 else []))
            rom[bk*4096:bk*4096+4096]=o; s.used.append(n)
        return bytes(rom)
