/* the cartridge against the reference engine, move for move and node for node */
#define NOMAIN
#include "../model/vcs15.c"
#undef C
#undef P
#include "../asm/sim.h"
static struct{char n[32];int v,b;}sy[20000];static int nsy;
static int S(const char*n){for(int i=0;i<nsy;i++)if(!strcmp(sy[i].n,n))return sy[i].v;fprintf(stderr,"no symbol %s\n",n);exit(1);}
static void load(void){if(!romload("asm/chess.df"))exit(1);FILE*f=fopen("asm/chess.sym","r");while(fscanf(f,"%31s %x %d",sy[nsy].n,&sy[nsy].v,&sy[nsy].b)==3)nsy++;fclose(f);}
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

int main(int ac,char**av){init();int skip=atoi(av[1]),n=atoi(av[2]);load();FILE*f=fopen("test/positions.txt","r");char l[512];int bads=0,done=0;int go=S("G_GO");
 const char*nm[]={"phase","setw","setb","passm","rookm"};
 while(done<n){for(int i=0;i<skip;i++)if(!fgets(l,512,f))goto end;*strchr(l,';')=0;fen(l);poke();u8 want[8];int w[]={S("phase"),S("setw"),S("setb"),S("passm"),S("passm")+1,S("rookm"),S("rookm")+1};for(int i=0;i<7;i++){want[i]=R(w[i]);R(w[i])=0;}
  bank=13;PC=S("THINK");if(!run(go,2000000))return 1;int d=0;for(int i=0;i<7;i++)if(R(w[i])!=want[i])d|=1<<i;int dr=(R(0x9c)&7)<<5|(R(0x9d)&7)<<2|(R(0x9e)&3),wd=clip((-score)>>1)+128;if(dr!=wd)d|=128;if(R(S("CAP"))!=attacked(ks[side],side^1)<<6)d|=256;
  if(R(S("slo"))|R(S("shi"))|R(S("ply")))d|=512;for(int q=0;q<64;q++){int p=bd[q]?0x80|COL(bd[q])<<6|TY(bd[q])<<3:0;if((R(0x80+q)&0xf8)!=p)d|=1024;}
  if(d){printf("%x draw %d/%d: %s\n",d,dr,wd,l);if(++bads>6)return 1;}done++;}
end:printf("set-up: %d positions, %d wrong, stack %02x\n",done,bads,lowsp);return bads>0;}
