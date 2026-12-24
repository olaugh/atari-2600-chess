/* the cartridge against the reference engine, move for move and node for node */
#define NOMAIN
#include "../model/vcs15.c"
#undef C
#undef P
#include "sim.h"
static struct{char n[32];int v,b;}sy[20000];static int nsy;
static int S(const char*n){for(int i=0;i<nsy;i++)if(!strcmp(sy[i].n,n))return sy[i].v;fprintf(stderr,"no symbol %s\n",n);exit(1);}
static char romf[600],symf[600];
static void load(void){if(!romload(romf))exit(1);FILE*f=fopen(symf,"r");while(fscanf(f,"%31s %x %d",sy[nsy].n,&sy[nsy].v,&sy[nsy].b)==3)nsy++;fclose(f);}
static int aENTER,aFIN,aIT,aSUMRET,aATTRET;
static int run(int stop,long max){long c0=clk;while(PC!=stop||bank!=13){step();if(bad||clk-c0>max){printf("STOPPED bad=%d pc=%04x bank=%d\n",bad,PC,bank);return 0;}}return 1;}
#define R(a) ram[(a)-0x80]
static void put8(int q,int v){R(0x80+q)|=v>>5;R(0x81+q)|=v>>2&7;R(0x82+q)|=v&3;}
static void put6(int q,int v){R(0x80+q)|=v>>3;R(0x81+q)|=v&7;}
static int phx,kwx,kbx;
static void poke(void){memset(ram,0,128);for(int s=0;s<64;s++)if(bd[s])R(0x80+s)=0x80|COL(bd[s])<<6|TY(bd[s])<<3;
 R(S("side"))=side<<6;R(S("castle"))=(castle&7)|(castle&8?0x80:0);R(S("ks"))=ks[0];R(S("ks")+1)=ks[1];
 static const int inc[7]={0,0,1,1,2,4,0};int ph=0;for(int s=0;s<64;s++)ph+=inc[TY(bd[s])];phx=ph>=21?0:ph>=15?1:ph>=9?2:ph>=4?3:4;
 int kw=((ks[0]&7)>=5)+((ks[0]&7)>=3),kb=((ks[1]&7)>=5)+((ks[1]&7)>=3);
 R(S("phase"))=phx;R(S("setw"))=6*(kw*3+kb)|(pairf[0]<<7);R(S("setb"))=6*(kb*3+kw)|(pairf[1]<<7);
 for(int c=0;c<2;c++)R(S("passm")+c)=passm[c],R(S("rookm")+c)=rookm[c];
 {int a=0,b=0;if(ep>=0){a=side?ep-8:ep+8;b=side?ep+8:ep-8;}put6(24,a);put6(26,b);if(repf>=0)put6(32,repf),put6(34,rept);}
 SP=0xff;clk=0;A=X=Y=0;}
/* UCI around the cartridge: the board is put into the console's RAM, its own code thinks, on its own timer */
#include <libgen.h>
static int tour,period; /* T=1: 40 moves in 2 hours, then 20 an hour */ static int useb; /* B=1: with the opening book */ static long secs=600; /* seconds for 60 moves: S=n */ static int bw,bs; static long total;
static void play(int clock,long mc){long c=mc;if(clock){if(!cmoves){if(tour){cmoves=period?20:40;cleft+=(period++?3600L:7200L)*1193182;}else{cmoves=60;cleft+=secs*1193182;}}long sh=cleft/(cmoves<Hor?cmoves:Hor);soft=sh/100*Soft;limit=sh/10*Hard;{long m=tour?20000000:secs*2500;if(limit>cleft-m)limit=cleft-m;}}else limit=c,soft=c/2;
 long tick=245760L*slow;int H=limit/tick;if(H<1)H=1;if(H>250)H=250;int s1=H-soft/tick;if(s1<0)s1=0;
 setup_eval();int sc=score;poke();put8(28,clip((-sc)>>1)+128);rom[11*4096+(S("SOFTB")&0xfff)-1]=s1;
 bank=13;PC=S("G_ATT");if(!run(aATTRET,100000))exit(1);R(S("CAP"))=fC<<6;if(useb){int st=S("START"),s2=S("START2");R(S("co"))=rand()>>4;PC=st;bank=13;while(!(bank==13&&(PC==s2||PC==aFIN))){step();if(bad||clk>5000000){printf("info string STOPPED in the book\n");exit(1);}}
  if(PC==aFIN){int f=(R(0x94)&7)*8+(R(0x95)&7),t=(R(0x96)&7)*8+(R(0x97)&7);printf("info string book, cycles %ld\nbestmove %c%c%c%c\n",clk,'a'+(f&7),'1'+(f>>3),'a'+(t&7),'1'+(t>>3));if(clock)cleft-=clk+100000,cmoves--;return;}}
 R(S("ticks"))=(swb&0x40)?S("LIMITA"):H; /* at A the cartridge has its own limit, just under 3 minutes */ clk=0;tset=0;tint=1024*slow;tval=255;
 PC=S("G_GO");long n=0;int it=0;while(!(PC==aFIN&&bank==13)){if(bank==11){if(PC==aENTER)n++;else if(PC==aIT)it++;}step();if(bad||clk>400000000000L){printf("info string STOPPED bad=%d pc=%04x bank=%d\n",bad,PC,bank);fflush(stdout);exit(1);}}
 #define G(q) ((R(0x80+q)&7)*8+(R(0x81+q)&7))
 int f=G(20),t=G(22);if(f==t)f=G(16),t=G(18);if(clock){cleft-=clk+100000;cmoves--;printf("info string clock %ld s left for %d moves\n",cleft/1193182,cmoves);if(cleft<0){puts("info string LOST ON TIME\nbestmove resign");return;}}
 printf("info depth %d nodes %ld string cycles %ld per %ld\n",it,n,clk,clk/(n+1));if(f==t)puts("bestmove 0000");else printf("bestmove %c%c%c%c%s\n",'a'+(f&7),'1'+(f>>3),'a'+(t&7),'1'+(t>>3),TY(bd[f])==PAWN&&(t>=56||t<8)?"q":"");}
int main(int ac,char**av){init();if(ac>1&&!strncmp(av[1],"S=",2))secs=atol(av[1]+2);for(int i=1;i<ac;i++)if(!strcmp(av[i],"B=1"))useb=1;else if(!strcmp(av[i],"T=1"))tour=1;else if(!strcmp(av[i],"F=1"))swb=0x40;else if(!strncmp(av[i],"K=",2))slow=atoi(av[i]+2);char me[500];strcpy(me,av[0]);char*d=dirname(me);sprintf(romf,"%s/%s.df",d,basename(av[0]));sprintf(symf,"%s/%s.sym",d,basename(av[0]));load();aENTER=S("ENTER");aFIN=S("FIN");aIT=S("ITDONE");aATTRET=S("ATTRET");
 static char b[65536];fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -");
 while(fgets(b,sizeof b,stdin)){b[strcspn(b,"\n")]=0;if(!strcmp(b,"uci"))puts("id name Atari 2600 cartridge\nuciok");else if(!strcmp(b,"isready"))puts("readyok");else if(!strcmp(b,"quit"))break;else if(!strcmp(b,"ucinewgame"))cleft=cmoves=period=0;
  else if(!strncmp(b,"position ",9))position(b);
  else if(!strncmp(b,"go",2)){char*p=strstr(b,"cycles ");if(p)play(0,atol(p+7));else play(1,0);}fflush(stdout);}}
