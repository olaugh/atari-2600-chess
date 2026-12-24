/* A 6507 with the Atari 2600's memory: 128 bytes of RAM (also the stack), the RIOT timer, a cartridge of
 * 64 KB (EF bank switching) or 128 KB (DF). Cycle counts as on the real chip (page crossings, taken branches); undocumented opcodes stop it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char u8; typedef unsigned short u16;
static u8 ram[128],rom[131072]; static int bank;static int swb; /* the console's switches: $40 = left difficulty A */ static int slow=1; /* long time controls: ticks of the big timer last so many times longer */ static long clk; static long tset; static int tint,tval; static int bad,lowsp=255;
static int hot=0xfc0,hotm=0xfe0,bankm=31;
static int romload(const char*n){FILE*f=fopen(n,"rb");if(!f)return 0;long l=fread(rom,1,sizeof rom,f);fclose(f);if(l==65536)hot=0xfe0,hotm=0xff0,bankm=15;else if(l!=131072)return 0;return 1;}
static u8 A,X,Y,SP,fN,fZ,fC,fV,fD,fI; static u16 PC;
static u8 rd(u16 a){a&=0x1fff;if(a&0x1000){if((a&hotm)==hot)bank=a&bankm;return rom[bank*4096+(a&0xfff)];}
 if((a&0x280)==0x80)return ram[a&127];
 if((a&0x280)==0x280){if((a&5)==4){long e=clk-tset;long t=tval-1-(e-1)/tint;if(e<=0)return tval;if(e>(long)tval*tint)return (u8)(255-(e-(long)tval*tint));return (u8)t;}if((a&7)==2)return swb;return 0;}return 0;}
static void wr(u16 a,u8 v){a&=0x1fff;if(a&0x1000){if((a&hotm)==hot)bank=a&bankm;return;}
 if((a&0x280)==0x80){ram[a&127]=v;return;}
 if((a&0x280)==0x280&&(a&0x14)==0x14){static const int iv[4]={1,8,64,1024};tint=iv[a&3]*((a&3)==3?slow:1);tval=v;tset=clk;}}
#define NZ(v) (fZ=!(v),fN=(u8)(v)>>7)
static void push(u8 v){wr(0x100+SP,v);SP--;if(SP<lowsp)lowsp=SP;}
static u8 pull(void){SP++;return rd(0x100+SP);}
static void adc(u8 v){int r=A+v+fC;fV=(~(A^v)&(A^r)&0x80)!=0;fC=r>255;A=r;NZ(A);}
static void cmp(u8 r,u8 v){fC=r>=v;NZ((u8)(r-v));}
static void step(void){u8 op=rd(PC++);u16 a=0;u8 v,m=(op>>2)&7,cc=op&3,hi=op>>5;int x=0,c=2;
#define W(l) (rd(l)|rd((l)+1)<<8)
#define BR(cond) {signed char o=(signed char)rd(PC++);if(cond){u16 n=PC+o;c+=1+((n^PC)>>8!=0);PC=n;}goto end;}
 if((op&31)==16){int f[4]={fN,fV,fC,fZ};BR(f[op>>6]==((op>>5)&1));}
 switch(op){case 0x00:bad=1;PC--;return;case 0x20:a=W(PC);PC++;push(PC>>8);push(PC&255);PC=a;c=6;goto end;
  case 0x60:PC=pull();PC|=pull()<<8;PC++;c=6;goto end;case 0x4c:PC=W(PC);c=3;goto end;
  case 0x6c:a=W(PC);PC=rd(a)|rd((a&0xff00)|((a+1)&255))<<8;c=5;goto end;
  case 0x48:push(A);c=3;goto end;case 0x68:A=pull();NZ(A);c=4;goto end;
  case 0x18:fC=0;goto end;case 0x38:fC=1;goto end;case 0xd8:fD=0;goto end;case 0x78:fI=1;goto end;case 0x58:fI=0;goto end;case 0xb8:fV=0;goto end;case 0xea:goto end;
  case 0xaa:X=A;NZ(X);goto end;case 0xa8:Y=A;NZ(Y);goto end;case 0x8a:A=X;NZ(A);goto end;case 0x98:A=Y;NZ(A);goto end;case 0xba:X=SP;NZ(X);goto end;case 0x9a:SP=X;goto end;
  case 0xe8:X++;NZ(X);goto end;case 0xc8:Y++;NZ(Y);goto end;case 0xca:X--;NZ(X);goto end;case 0x88:Y--;NZ(Y);goto end;
  case 0x0a:fC=A>>7;A<<=1;NZ(A);goto end;case 0x4a:fC=A&1;A>>=1;NZ(A);goto end;case 0x2a:{u8 o=A>>7;A=A<<1|fC;fC=o;NZ(A);goto end;}case 0x6a:{u8 o=A&1;A=A>>1|fC<<7;fC=o;NZ(A);goto end;}}
 if(cc==1){int st=hi==4;switch(m){case 0:v=rd(PC++)+X;a=rd(v)|rd((u8)(v+1))<<8;c=6;break;case 1:a=rd(PC++);c=3;break;case 2:a=PC++;c=2;break;case 3:a=W(PC);PC+=2;c=4;break;
   case 4:v=rd(PC++);a=rd(v)|rd((u8)(v+1))<<8;x=((a&255)+Y)>>8;a+=Y;c=5+(st?1:x);break;case 5:a=(u8)(rd(PC++)+X);c=4;break;
   case 6:a=W(PC);PC+=2;x=((a&255)+Y)>>8;a+=Y;c=4+(st?1:x);break;case 7:a=W(PC);PC+=2;x=((a&255)+X)>>8;a+=X;c=4+(st?1:x);break;}
  clk+=c-1;if(st){if(m==2){bad=2;return;}wr(a,A);}else{v=rd(a);switch(hi){case 0:A|=v;NZ(A);break;case 1:A&=v;NZ(A);break;case 2:A^=v;NZ(A);break;case 3:adc(v);break;case 5:A=v;NZ(A);break;case 6:cmp(A,v);break;case 7:adc(~v);break;}}
  clk+=1;return;}
 if(cc==2||cc==0){int ix=(op==0x96||op==0xb6||op==0xbe)?Y:X;switch(m){case 0:a=PC++;c=2;break;case 1:a=rd(PC++);c=3;break;case 3:a=W(PC);PC+=2;c=4;break;case 5:a=(u8)(rd(PC++)+ix);c=4;break;case 7:a=W(PC);PC+=2;x=((a&255)+ix)>>8;a+=ix;c=4+x;break;default:bad=3;return;}
  if(cc==0){clk+=c-1;switch(hi){case 1:if(m!=1&&m!=3)goto ill;v=rd(a);fZ=!(A&v);fN=v>>7;fV=v>>6&1;break;case 4:if(m==0||m==7)goto ill;wr(a,Y);break;case 5:Y=rd(a);NZ(Y);break;case 6:if(m>3)goto ill;cmp(Y,rd(a));break;case 7:if(m>3)goto ill;cmp(X,rd(a));break;default:goto ill;}clk+=1;return;}
  if(hi==4){if(m==0||m==7)goto ill;clk+=c-1;wr(a,X);clk+=1;return;}if(hi==5){clk+=c-1;X=rd(a);NZ(X);clk+=1;return;}
  if(m==0)goto ill;clk+=c+1+(m==7&&!x);v=rd(a);switch(hi){case 0:fC=v>>7;v<<=1;break;case 1:{u8 o=v>>7;v=v<<1|fC;fC=o;break;}case 2:fC=v&1;v>>=1;break;case 3:{u8 o=v&1;v=v>>1|fC<<7;fC=o;break;}case 6:v--;break;case 7:v++;break;}
  NZ(v);wr(a,v);clk+=1;return;}
 ill:bad=4;return;
 end:clk+=c;}
