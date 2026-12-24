/* Microchess (Peter Jennings, KIM-1, 1976) as a UCI engine: its own 6502 code, cycles counted, 1 MHz. usage: microchess_uci mc.bin LEVEL
   LEVEL 1 super blitz, 2 blitz, 3 normal: the manual's changes at 02F2 and 018B. What the manual leaves to the player (rooks after castling,
   en passant, queens) is done here as it says; a second queen takes the place of the best captured piece. */
#include "kim.h"
#include "pos.h"
static u8 img[0x1800]; static int level;
static int sq(int s){int f=s&7,r=s>>3;return stm?(7-r)*16+f:r*16+7-f;}
static int un(int x){int r=x>>4,f=x&7;return stm?(7-r)*8+f:r*8+7-f;}
static const char slot[]="kqrrbbnnpppppppp";
static void side(int base,int black){for(int i=0;i<16;i++)mem[base+i]=0xcc;
 for(int pass=0;pass<2;pass++)for(int s=0;s<64;s++){char p=pc[s];if(!p||(p>='a')!=black)continue;p|=32;int i;for(i=0;i<16;i++)if(slot[i]==p&&(mem[base+i]==0xcc||mem[base+i]==sq(s)))break;
  if(i<16)mem[base+i]=sq(s);else if(pass){for(i=1;i<16&&mem[base+i]!=0xcc;i++);if(i<16)mem[base+i]=sq(s);}}}
static void go(void){memset(mem,0,65536);memcpy(mem,img,0x1800);mem[0x2f2]=level==3?8:0;mem[0x18b]=level==1?0xff:0xfb;side(0x50,stm);side(0x60,!stm);mem[0xdc]=0;mem[0xb2]=0xc8;
 fD=0;SP=0xff;clk=0;bad=0;push(0xef);push(0xff);PC=0x3a2;/* returns to F000: no move */
 while(PC!=0&&PC!=0xf000){if(PC==0x1f1f){clk+=3000;PC=pull();PC|=pull()<<8;PC++;continue;}step();if(bad||clk>40000000000L){printf("info string STOPPED bad=%d pc=%04x\n",bad,PC);fflush(stdout);exit(1);}}
 printf("info depth %d string cycles %ld score %d\n",level,clk,mem[0xfa]);if(PC==0xf000){puts("bestmove resign");return;}
 int f=un(mem[0xfa]),t=un(mem[0xb1]);printf("bestmove %c%c%c%c",97+(f&7),49+(f>>3),97+(t&7),49+(t>>3));
 if((pc[f]|32)=='p'&&(t>55||t<8)){side(0x50,stm);int i;for(i=1;i<8&&mem[0x50+i]!=0xcc;i++);putchar(i<8?slot[i]:'q');}puts("");}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");if(!f||fread(img,1,0x1800,f)!=0x1800)return 1;level=atoi(v[2]);static char b[65536];setvbuf(stdout,0,_IOLBF,0);
 while(fgets(b,sizeof b,stdin)){b[strcspn(b,"\n")]=0;if(!strcmp(b,"uci"))puts("id name Microchess 1976\nuciok");else if(!strcmp(b,"isready"))puts("readyok");else if(!strcmp(b,"quit"))break;
  else if(!strncmp(b,"position ",9)){position(b);char*m=mvpart?strtok(mvpart," "):0;for(;m;m=strtok(0," "))applymv(m);}else if(!strncmp(b,"go",2))go();}}
