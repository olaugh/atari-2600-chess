/* the cartridge against the reference engine, move for move and node for node */
#define NOMAIN
#include "../model/vcs15.c"
#undef C
#undef P
#include "../asm/sim.h"
static struct{char n[32];int v,b;}sy[20000];static int nsy;
static int S(const char*n){for(int i=0;i<nsy;i++)if(!strcmp(sy[i].n,n))return sy[i].v;fprintf(stderr,"no symbol %s\n",n);exit(1);}
static void load(void){if(!romload(getenv("ROMEF")?getenv("ROMEF"):"asm/chess.df"))exit(1);FILE*f=fopen(getenv("ROMSYM")?getenv("ROMSYM"):"asm/chess.sym","r");while(fscanf(f,"%31s %x %d",sy[nsy].n,&sy[nsy].v,&sy[nsy].b)==3)nsy++;fclose(f);}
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
static int aMOBR;static int sweepbad;
static void sweepchk(void){u8 sv[64];memcpy(sv,bd,64);for(int q=0;q<64;q++){int b=R(0x80+q);bd[q]=b&0x80?(b>>3&7)|(b>>3&8):0;}int w=(u8)(extra()>>1),g=R(S("half"));memcpy(bd,sv,64);if(w!=g&&sweepbad++<4){printf("sweep %d should be %d phase %d ko %d %d ka %d %d q %02x %02x: ",(s8)g,(s8)w,R(S("phase")),R(S("ko")),R(S("ko")+1),R(S("ka")),R(S("ka")+1),R(S("qw")),R(S("qb")));for(int q=0;q<64;q++)printf("%02x%s",R(0x80+q)&0xf8,q%8==7?" ":"");puts("");}}
static int tr;static long pf[32][4096];static int PF;
int main(int ac,char**av){init();MaxD=ac>1?atoi(av[1]):3;int n=ac>2?atoi(av[2]):200,skip=ac>3?atoi(av[3]):1000;tr=ac>4;load();aENTER=S("ENTER");aFIN=S("FIN");aIT=S("ITDONE");aSUMRET=S("SUMRET");aATTRET=S("ATTRET");aMOBR=S("MOBR");
 FILE*f=fopen("test/positions.txt","r");char l[512];int bads=0,done=0;double tc=0,tn=0;long worst=0;
 while(done<n&&fgets(l,512,f)){for(int i=1;i<skip;i++)if(!fgets(l,512,f))break;*strchr(l,';')=0;fen(l);
  if(done%3==1){nr=0;scan(0,1,rcb);for(int i=done%7;i<nr;i++)if(TY(bd[rl[i][0]])!=PAWN&&!(TY(bd[rl[i][0]])==KING&&abs(rl[i][0]-rl[i][1])==2)){repf=rl[i][0];rept=rl[i][1];break;}}
  poke();PC=S("G_SUM");bank=13;if(!run(aSUMRET,1000000))return 1;int sc=(s8)R(S("shi"))*256+R(S("slo"));if(sc!=score){printf("score %d, should be %d: %s\n",sc,score,l);if(++bads>5)return 1;continue;}
  R(S("slo"))=R(S("shi"))=0;put8(28,clip((-score)>>1)+128);R(S("CAP"))=0;
  PC=S("G_ATT");if(!run(aATTRET,100000))return 1;int ck=fC,cm=attacked(ks[side],side^1);if(ck!=cm){printf("check %d %d %s\n",ck,cm,l);return 1;}R(S("CAP"))=ck<<6;
  root0=score;cyc=0;nodes=0;stop=0;maxply=0;pvf=-1;for(int i=0;i<32;i++)killf[i]=-1;k2f=-1;limit=1L<<60;
  PC=S("G_GO");bank=13;clk=0;long an=0;int ok=1;tset=clk;tint=1024;tval=255;
  if(tr)printf("%s\n",l);
  for(int d=1;d<=MaxD&&ok;d++){rootf=-1;roott=-1;nodes=0;an=1;int al=search(0,d,-MATE,MATE,1);
   while(PC!=aIT||(bank!=11)){static int aREP;if(!aREP)aREP=S("REPHIT");if(PC==aREP&&bank==11)an++;if(PC==aMOBR&&bank==11)sweepchk();if(PC==aENTER&&bank==11){an++;R(S("ticks"))=200;if(tr&&an>atoi(av[4])&&an<atoi(av[4])+5){printf("enter %ld ply %d moves",an,X);for(int i=0;i<X;i++)printf(" %02x%02x",R(S("FR")+i),R(S("TO")+i));printf(" score %d\n",(s8)R(S("shi"))*256+R(S("slo")));}}if(tr&&an>=atoi(av[4])&&an<atoi(av[4])+3){static const char*w[]={"MAKE","CAPGOT","QGOT","DESCEND","AFTER","RETURN","KRET","LEGAL",0};for(int i=0;w[i];i++)if(PC==S(w[i])&&bank==(i==0||i==7?12:11))printf("  %s ply %d from %d to %d bk %02x bf %d bt %d thr %02x V %02x al %02x st %02x chk %02x\n",w[i],R(0xc1),R(S("FR")+R(0xc1)),R(S("TO")+R(0xc1)),R(S("bk")),R(S("bf")),R(S("bt")),R(S("thr")),R(S("V")),R(S("AL")+R(0xc1)),R(S("ST")+R(0xc1)),R(S("chk")));}
   {int p0=PC&4095,b0=bank;long c0=clk;step();pf[b0][p0]+=clk-c0;}if(bad||clk>400000000L){printf("STOPPED bad=%d pc=%04x bank=%d sp=%02x: %s\n",bad,PC,bank,SP,l);return 1;}}
   int F=R(0x80+20)%8*8+R(0x80+21)%8,T=R(0x80+22)%8*8+R(0x80+23)%8;if(rootf<0)rootf=roott=0;int av=R(S("AL"))-128;
   if(an!=nodes||F!=rootf||T!=roott||(rootf!=roott&&av!=al)){printf("DIFFERS at depth %d: nodes %ld/%ld move %d-%d/%d-%d value %d/%d : %s\n",d,an,nodes,F,T,rootf,roott,av,al,l);ok=0;bads++;}
   tn+=an;if(rootf==roott)break;pvf=rootf;pvt=roott;while(PC==aIT)step();
   /* go on to the next iteration, or stop */
   if(d<MaxD){int go=0;while(1){if(PC==S("ITER")&&bank==11){go=1;break;}if(PC==aFIN&&bank==13)break;step();}if(!go)break;}}
  tc+=clk;done++;if(bads>8)return 1;for(int s=0;s<64;s++){int p=bd[s]?0x80|COL(bd[s])<<6|TY(bd[s])<<3:0;if((R(0x80+s)&0xf8)!=p&&ok){printf("board changed: %s\n",l);bads++;break;}}}
 if(getenv("PROF")){FILE*o=fopen(getenv("PROF"),"w");for(int b=0;b<32;b++)for(int i=0;i<4096;i++)if(pf[b][i])fprintf(o,"%d %x %f\n",b,i+0xf000,pf[b][i]/tn);fclose(o);}
 printf("%d positions, %d bad, %.0f nodes, %.0f cycles per node, lowest stack %02x\n",done,bads,tn,tc/tn,lowsp);return bads>0;}
