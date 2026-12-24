/* Atari Video Chess (1979, 4 KB) as a UCI engine: the real ROM on a 6507, from its own reset. usage: vchess_uci ROM GAME
   GAME 1-8 as on the console. The board is put in its memory while it waits for the player ($F41C), then it is told that the player has moved;
   the time is counted from there to the moment when it makes its own move ($FA5D), at 1.193182 MHz. White: right difficulty A. */
#define OWNMEM
#include "kim.h"
#include "pos.h"
static int mvno; static u8 cart[4096],start[2][128]; static int level; static long tw; static int tv;
static u8 rd(u16 a){if(a&0x1000)return cart[a&4095];if(!(a&0x80))return 0xbf;/* fire not pressed */if(!(a&0x200))return ram[a&127];
 if(a&4){long d=(clk-tw)/64;return d<=tv?tv-d:255;}return (a&7)==0?0xff:(a&7)==2?swb:0;}
static void wr(u16 a,u8 v){if(a&0x1000)return;if(!(a&0x80))return;if(!(a&0x200))ram[a&127]=v;else if(a&0x14)tv=v,tw=clk;}
#define M(a) ram[(a)-0x80]
static int ck(void){if(bad){printf("info string STOPPED bad=%d pc=%04x\n",bad,PC);fflush(stdout);exit(1);}return 1;}
static void boot(int w){swb=0x0b|(w?0x80:0);memset(ram,0,128);clk=tw=tv=0;bad=fD=0;SP=0xff;PC=0xf000;
 for(long e=0;clk<4000000&&ck();step());/* a few seconds, then press Reset */swb&=~1;for(long t=clk+100000;clk<t&&ck();step());swb|=1;for(long t=clk+400000;clk<t&&ck();step());
 while(PC!=0xf41c)step(),ck();memcpy(start[w],ram,128);}
static int ix(int s){return stm?s^56:s;} /* its own pieces are at the top */
static void go(int rights,int ds,int dt){int w=!stm;boot(w);
 for(int s=0;s<64;s++){char p=pc[s];int c=0;if(p){c=strchr("kqbnrp",p|32)-"kqbnrp"+0;const char*q="kqbnrp";c=strchr(q,p|32)-q+1;if((p>='a')!=stm)c+=8;}int a=0x80+ix(s);M(a)=(M(a)&0xf0)|c;}
 int own=stm?rights>>2:rights&3,opp=stm?rights&3:rights>>2; /* bit 0 king side, 1 queen side */
 int f[6]={!own,!opp,!(own&2),!(own&1),!(opp&2),!(opp&1)};for(int i=0;i<6;i++)M(0x82+i)=(M(0x82+i)&~0x40)|(f[i]?0x40:0);
 int k=-1,alone=1;for(int s=0;s<64;s++)if(pc[s]&&(pc[s]>='a')!=stm){if((pc[s]|32)=='k')k=s;else alone=0;}
 int sr=k,tg=k,pi=9;if(ds>=0){sr=ds;tg=dt;pi=14;M(0x80+ix(dt))&=0xf0;M(0x80+ix(ds))=(M(0x80+ix(ds))&0xf0)|14;}
 M(0xd9)=ix(sr);M(0xda)=ix(tg);M(0xdb)=pi;M(0xdc)=0;M(0xdd)=0;M(0xf3)=0xc0;M(0xf4)=0;M(0xf5)=0;M(0xf6)=0;M(0xf7)=0xff;M(0xe2)=0x80|(alone?0x40:0);M(0xe4)=mvno;M(0xea)=level-1;{unsigned h=2166136261u;for(int i=0;i<64;i++)h=(h^(u8)pc[i])*16777619u;M(0xd3)=getenv("D3")?strtol(getenv("D3"),0,16):h>>13;} /* the frame counter, by which it varies its play: a different value for each position */
 long t0=clk;int c0=0;while(PC!=0xfa5d){step();ck();if(PC==0xfa30)c0=M(0xc0);if(clk-t0>60000000000L){puts("info string STOPPED too long");fflush(stdout);exit(1);}}
 int a=ix(M(0xd4)),b=ix(M(0xd5));printf("info depth %d string cycles %ld seconds %.2f score %d\n",level,clk-t0,(clk-t0)/1193182.,c0);
 if(a==b){puts("bestmove resign");return;}
 printf("bestmove %c%d%c%d%s\n",97+(a&7),1+(a>>3),97+(b&7),1+(b>>3),(pc[a]|32)=='p'&&(b<8||b>55)?"q":"");}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");if(!f||fread(cart,1,4096,f)!=4096)return 1;level=atoi(v[2]);static char b[65536];setvbuf(stdout,0,_IOLBF,0);int rights=0,ds=-1,dt=-1;
 while(fgets(b,sizeof b,stdin)){b[strcspn(b,"\n")]=0;if(!strcmp(b,"uci"))puts("id name Video Chess\nuciok");else if(!strcmp(b,"isready"))puts("readyok");else if(!strcmp(b,"quit"))break;
  else if(!strncmp(b,"position ",9)){position(b);char x[8][16]={""};sscanf(fenpart,"%15s",x[0]);char bd[100],s2[4],cs[8],ep[8];int hm=0,fm=1;sscanf(fenpart,"%99s %3s %7s %7s %d %d",bd,s2,cs,ep,&hm,&fm);
   rights=(strchr(cs,'K')?1:0)|(strchr(cs,'Q')?2:0)|(strchr(cs,'k')?4:0)|(strchr(cs,'q')?8:0);ds=dt=-1;if(ep[0]!='-'){int e=ep[0]-97+8*(ep[1]-49);ds=stm?e-8:e+8;dt=stm?e+8:e-8;}
   int n=2*(fm-1)+stm;for(char*m=mvpart?strtok(mvpart," "):0;m;m=strtok(0," ")){int fr=m[0]-97+8*(m[1]-49),to=m[2]-97+8*(m[3]-49);ds=-1;if((pc[fr]|32)=='p'&&abs(fr-to)==16)ds=fr,dt=to;
     for(int i=0;i<2;i++){int q=i?to:fr;if(q==4)rights&=~3;if(q==60)rights&=~12;if(q==7)rights&=~1;if(q==0)rights&=~2;if(q==63)rights&=~4;if(q==56)rights&=~8;}applymv(m);n++;}mvno=n/2;}
  else if(!strncmp(b,"go",2))go(rights,ds,dt);}}
