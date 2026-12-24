/* PC model of the Atari 2600 engine: one board of 64 bytes, a small record per ply, no hash table, no piece or
 * move lists (moves are found by scanning the board, again for every capture tried). Time is counted in 6507
 * cycles by the C() costs, which assume move generation unrolled for every square. UCI. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef PSTH
#define PSTH "pst.h"
#endif
#include PSTH
typedef signed char s8; typedef unsigned char u8; typedef unsigned u32;
enum {EMPTY,PAWN,KNIGHT,BISHOP,ROOK,QUEEN,KING};
#define P(n,d) static int n=d;
#define PARAMS P(MAXP,8) P(FullP,5) P(QOrd,0) P(QThr,1) P(Lmr2,20) P(LmpA,30) P(LmpB,40) P(NullD,3) P(Ext,1) P(Hor,40) P(Soft,51) P(Hard,39) P(Chg,0) P(Unit,6) P(Fut1,21) P(Fut2,43) P(Rfp,13) P(Null,0) P(NullR,2) P(Lmr,2) P(LmrD,3) P(Kill,1) P(Delta,12) P(ChkExt,1) P(QMax,6) P(Lmp1,0) P(See,1) P(CycPct,100) P(KillP,3) P(RepM,1) P(Rep,0) P(RepB,8) P(XE,14) P(XW,100) P(XL,5) P(QRev,1) P(K2,1) P(XC,0) P(Mw,1) P(KQ,3) P(KO,1) P(ThP,0) P(ThM,0) P(ThS,0) P(RepA,1) 
PARAMS
#undef P
static struct{const char*n;int*p;}prm[]={
#define P(n,d) {#n,&n},
PARAMS
};
static u8 bd[64]; /* type, +8 for black */
static int side,ep=-1,castle,score,ks[2];  /* score: White's view, units */
static u8 pt[2][7][64]; static int pv[7],tempo;
static long cyc,limit,nodes; static int stop,MaxD=6;
#define C(n)
enum{eNODE,eEVAL,eSCAN,ePIECE,eSTEP,eCAND,eMAKE,eCAPT,eCHK,eATT,eQUIET,eQSKIP,eKILL,eEVQ,NE};static long cost[NE]={111,111,623,60,0,149,1589,197,0,0,0,97,1065,0},evn[NE];
#define E(k,n) (evn[k]+=(n),cyc+=(long)(n)*cost[k])
static signed char ray[64][8][8],kn[64][9]; /* -1 ends */
static const int DF[8]={1,1,-1,-1,0,0,1,-1},DR[8]={1,-1,1,-1,1,-1,0,0};
static void init(void){static const int kf[8]={1,2,2,1,-1,-2,-2,-1},kr[8]={2,1,-1,-2,-2,-1,1,2};
 for(int s=0;s<64;s++){int f=s&7,r=s>>3,n=0;for(int d=0;d<8;d++){int k=0;for(int x=f+DF[d],y=r+DR[d];x>=0&&x<8&&y>=0&&y<8;x+=DF[d],y+=DR[d])ray[s][d][k++]=y*8+x;ray[s][d][k]=-1;
  x:;int X=f+kf[d],Y=r+kr[d];if(X>=0&&X<8&&Y>=0&&Y<8)kn[s][n++]=Y*8+X;}kn[s][n]=-1;}}
#define COL(p) ((p)>>3)
#define TY(p) ((p)&7)
static u8 passm[2],rookm[2],pairf[2];static int ext[13]; /* files, worked out at the root */
static int curb,extra0;static int val(int p,int s){int c=COL(p),t=TY(p),v=pt[c][t][c?s^56:s],b=1<<(s&7);C(4);
 if(!Ext)return v;
 if(t==PAWN&&passm[c]&b)v+=ext[(c?s^56:s)>>3];else if(t==ROOK&&rookm[c]&b)v+=ext[rookm[c^1]&b?9:8];else if(t==BISHOP&&pairf[c])v+=ext[10];return v;}
static void add(int p,int s){score+=COL(p)?-val(p,s):val(p,s);}
static void setup_eval(void){ /* at the root: the tables for this phase and these kings */
 static const int inc[7]={0,0,1,1,2,4,0};int ph=0;for(int s=0;s<64;s++)if(bd[s]){ph+=inc[TY(bd[s])];if(TY(bd[s])==KING)ks[COL(bd[s])]=s;}
 int b=ph>=21?0:ph>=15?1:ph>=9?2:ph>=4?3:4,kw,kb;kw=((ks[0]&7)>=5)+((ks[0]&7)>=3);kb=((ks[1]&7)>=5)+((ks[1]&7)>=3);
 for(int c=0;c<2;c++){curb=b;int k=b*9+(c?kb*3+kw:kw*3+kb);for(int t=0;t<6;t++)for(int s=0;s<64;s++){int v=PST[k][t][s]+(t==5?600:0);v=(v+Unit/2)/Unit;pt[c][t+1][s]=v<0?0:v>255?255:v;}}
 for(int t=1;t<6;t++){long a=0;for(int k=b*9;k<b*9+9;k++)for(int s=8;s<56;s++)a+=PST[k][t-1][s];pv[t]=a/(9*48*Unit);}pv[6]=255;
 for(int i=0;i<13;i++)ext[i]=EXT[b][i]>=0?(EXT[b][i]+Unit/2)/Unit:-((-EXT[b][i]+Unit/2)/Unit);
 {int lo[2][8],hi[2][8],nb[2]={0,0};for(int c=0;c<2;c++)for(int f=0;f<8;f++)lo[c][f]=9,hi[c][f]=-1;
  for(int s=0;s<64;s++){int p=bd[s],c=COL(p),r=c?7-(s>>3):s>>3,f=s&7;if(TY(p)==PAWN){if(r<lo[c][f])lo[c][f]=r;if(r>hi[c][f])hi[c][f]=r;}if(TY(p)==BISHOP)nb[c]++;}
  for(int c=0;c<2;c++){passm[c]=rookm[c]=0;pairf[c]=nb[c]>1;for(int f=0;f<8;f++){if(hi[c][f]<0)rookm[c]|=1<<f;else{int ok=1;for(int g=f-1;g<=f+1;g++)if(g>=0&&g<8&&hi[c^1][g]>=0&&7-lo[c^1][g]>hi[c][f])ok=0;if(ok)passm[c]|=1<<f;}}}}
 tempo=TEMPO[b]/Unit/2;score=0;for(int s=0;s<64;s++)if(bd[s])add(bd[s],s);}
static int attacked(int s,int by){ /* unrolled from the king's square */
 C(24);for(int d=0;d<8;d++)for(int i=0;;i++){int t=ray[s][d][i];if(t<0)break;C(5);int p=bd[t];if(!p)continue;C(8);
   if(COL(p)==by){int y=TY(p);C(8);if(y==QUEEN||y==(d<4?BISHOP:ROOK)||(y==KING&&i==0))return 1;if(y==PAWN&&i==0&&d<4&&(by?DR[d]>0:DR[d]<0))return 1;}break;}
 for(int i=0;kn[s][i]>=0;i++){C(8);if(bd[kn[s][i]]==(KNIGHT|by<<3))return 1;}return 0;}
typedef struct{int from,to,cap,castle,ep,promo,score,ks;}Undo;
static const u8 cm[64]={2,0,0,0,3,0,0,1,[56]=8,[60]=12,[63]=4};
static void make(int f,int t,int promo,Undo*u){int p=bd[f],c=side;u->from=f;u->to=t;u->cap=bd[t];u->castle=castle;u->ep=ep;u->promo=0;u->score=score;u->ks=ks[c];
 E(eMAKE,1);if(u->cap){E(eCAPT,1);int k=val(u->cap,t);score+=c?-k:k;C(25);}
 add(p,t);{int k=val(p,f);score-=c?-k:k;}bd[t]=p;bd[f]=0;
 if(TY(p)==PAWN){C(15);if(t==ep&&ep>=0){int q=t^8;u->promo=2;int k=val(bd[q],q);score+=c?-k:k;bd[q]=0;}
  else if(t>=56||t<8){int k=val(p,t),q=(promo?promo:QUEEN)|c<<3;score-=c?-k:k;bd[t]=q;add(q,t);u->promo=1;}}
 ep=TY(p)==PAWN&&(f^t)==16?(f+t)/2:-1;
 if(TY(p)==KING){ks[c]=t;if(t-f==2||f-t==2){int rf=t>f?t+1:t-2,rt=(f+t)/2,r=bd[rf];int k=val(r,rf);score-=c?-k:k;add(r,rt);bd[rt]=r;bd[rf]=0;u->promo=3;C(80);}}
 castle&=~(cm[f]|cm[t]);side^=1;}
static void unmake(Undo*u){C(100);side^=1;int c=side,f=u->from,t=u->to,p=bd[t];if(u->promo==1)p=PAWN|c<<3;bd[f]=p;bd[t]=u->cap;
 if(u->promo==2)bd[t^8]=PAWN|(c^1)<<3;if(u->promo==3){int rf=t>f?t+1:t-2,rt=(f+t)/2;bd[rf]=bd[rt];bd[rt]=0;}
 castle=u->castle;ep=u->ep;score=u->score;ks[c]=u->ks;}
/* every pseudo-legal move of the side to move, in scan order; cb returns 1 to stop */
#define EMIT(T,Q) do{if(cb(f,T,Q))return 1;}while(0)
static int curchk;static int incap;static int qrev;/* quiets are scanned from h8 down */ static int scan(int caps,int quiets,int(*cb)(int,int,int)){int c=side;C(330);
 for(int j=0;j<64;j++){int f=qrev?63-j:j,p=bd[f];if(!p||COL(p)!=c)continue;int y=TY(p);if(incap)E(ePIECE,1);
  if(y==PAWN){int u=c?-8:8,l=(f>>3)==(c?1:6);C(14);
   if(l?caps:quiets){int t=f+u;C(5);if(!bd[t]){EMIT(t,0);t+=u;if((f>>3)==(c?6:1)){C(5);if(!bd[t])EMIT(t,0);}}}
   if(caps)for(int d=-1;d<2;d+=2){int x=(f&7)+d;if(x<0||x>7)continue;int t=f+u+d;C(8);if((bd[t]&&COL(bd[t])!=c)||t==ep){C(12);EMIT(t,bd[t]?bd[t]:PAWN);}}
  }else if(y==KNIGHT){for(int i=0;kn[f][i]>=0;i++){int t=kn[f][i];C(7);if(!bd[t]?quiets:(COL(bd[t])!=c&&caps)){C(12);EMIT(t,bd[t]);}}}
  else{int a=y==ROOK?4:0,b=y==BISHOP?4:8;for(int d=a;d<b;d++)for(int i=0;;i++){int t=ray[f][d][i];if(t<0)break;if(incap)E(eSTEP,1);int q=bd[t];if(!q){if(quiets){C(12);EMIT(t,0);}}else{C(7);if(COL(q)!=c&&caps){C(12);EMIT(t,q);}break;}if(y==KING)break;}
   if(y==KING&&quiets&&castle&(c?12:3)&&f==(c?60:4)){C(40);
    if(castle&(c?4:1)&&!bd[f+1]&&!bd[f+2]&&!attacked(f,c^1)&&!attacked(f+1,c^1))EMIT(f+2,0);
    if(castle&(c?8:2)&&!bd[f-1]&&!bd[f-2]&&!bd[f-3]&&!attacked(f,c^1)&&!attacked(f-1,c^1))EMIT(f-2,0);}}}
 return 0;}
/* the next capture in order of value: the best after (lk,lf,lt) */
static int lk,lf,lt,pass,bk,bf,bt;
static int pawn_guard(int t){int e=side^1,r=(t>>3)+(e?1:-1);C(16);if(r<0||r>7)return 0;for(int d=-1;d<2;d+=2){int x=(t&7)+d;if(x>=0&&x<8&&bd[r*8+x]==(PAWN|e<<3))return 1;}return 0;}
static int thr;
static int pickcb(int f,int t,int q){int v=q?TY(q):6,k=v*8+7-TY(bd[f]);if(v<thr)return 0;E(eCAND,1);
 if(!(k<lk||(k==lk&&(f>lf||(f==lf&&t>lt)))))return 0;
 if(!(k>bk||(k==bk&&(f<bf||(f==bf&&t<bt)))))return 0;bk=k;bf=f;bt=t;C(12);return 0;}
static int nextcap(int*k,int*f,int*t){lk=*k;lf=*f;lt=*t;bk=-1;E(eSCAN,1);incap=1;scan(1,0,pickcb);incap=0;if(bk<0)return 0;*k=bk;*f=bf;*t=bt;return 1;}
/* the next quiet move after (qf,qt) in scan order */
static int qf,qt,qseen,nf,nt;
static int qpass,qskip;static int qcb(int f,int t,int q){(void)q;if(!qseen){if(f==qf&&t==qt)qseen=1;return 0;}
 if(QOrd){int g=val(bd[f],t)-val(bd[f],f);if((g>=QThr)==qpass){qskip++;return 0;}}nf=f;nt=t;return 1;}
static int nextquiet(int*f,int*t){long s=cyc;qf=*f;qt=*t;qseen=qf<0;qskip=0;qrev=QRev;int r=scan(0,1,qcb);qrev=0;cyc=s;E(eQUIET,1);{int a=*f<0?0:QRev?63-*f:*f,b=r?QRev?63-nf:nf:64;for(int i=a;i<b;i++)E(eQSKIP,1);}/* it resumes where it was */if(!r)return 0;*f=nf;*t=nt;return 1;}
static int iskill;static int kf0,kt0;static int kcb(int f,int t,int q){(void)q;if(f==kf0&&t==kt0)return iskill=1;return 0;}
static int pseudoquiet(int f,int t){int p=bd[f];E(eKILL,1);if(!p||COL(p)!=side||bd[t]||(TY(p)==KING&&(t-f==2||f-t==2)))return 0;long s=cyc;kf0=f;kt0=t;iskill=0;scan(0,1,kcb);cyc=s;C(60);return iskill;}
#define MATE 125
static int clip(int v){return v>120?120:v<-120?-120:v;}
static int root0; /* the root's score: bounds are 8 bits, in 2 units, around it */

static int extra(void){ /* one sweep over the board, one counter, in quarters of 12 cp; White's view. No tables in RAM needed. */
 int x=0,Q[2]={0,0};for(int s=0;s<64;s++)if(bd[s]&&TY(bd[s])==QUEEN)Q[COL(bd[s])]=1;
 for(int s=0;s<64;s++){int p=bd[s];if(!p)continue;int c=COL(p),y=TY(p),g=c?-1:1,m=0;if(XE&512&&c!=side)continue;
#define THR(t,w) if(bd[t]&&COL(bd[t])!=c&&TY(bd[t])<KING&&TY(bd[t])>y+(y==KNIGHT))m+=(w)+(c==side?ThS:0)
  if(y==PAWN){if(!ThP)continue;int f=s&7,u=c?-8:8;if(f&&TY(bd[s+u-1])>1)THR(s+u-1,ThP);if(f<7&&TY(bd[s+u+1])>1)THR(s+u+1,ThP);}
  else if(y==KNIGHT){if(!(XE&1)&&!ThM)continue;for(int i=0;kn[s][i]>=0;i++){int t=kn[s][i];if(XE&1&&!bd[t])m+=Mw;if(ThM)THR(t,ThM);}}
  else if(y==KING){if(curb<3)for(int d=0;d<8;d++)for(int i=0;ray[s][d][i]>=0&&!bd[ray[s][d][i]];i++)m-=Q[!c]?KQ:d>3?KO:0;}
  else if(XE>>(y-2)&1)for(int d=y==ROOK?4:0;d<(y==BISHOP?4:8);d++)for(int i=0;ray[s][d][i]>=0;i++){int t=ray[s][d][i];if(bd[t]){if(y<QUEEN&&ThM)THR(t,ThM);break;}m+=Mw;}
  x+=g*m;}
 return (s8)x;}
static long nev,nex;
/* the plain score; with x: plus half the sweep's count (White's view), as the 6507 does it */
static int evalx(int x){int v=(score-root0)+x;v=side?-v:v;v+=tempo;E(eEVAL,1);return clip(v>>1);}
static int eval(void){return evalx(0);}
static int repf=-1,rept;static int killf[32],killt[32],k2f,k2t;/* the last but one killer of ply 1 */static int maxply;
static unsigned short rh[64];static int nrh;/* fingerprints of the positions after our last moves, newest last */ static unsigned short zb[16][64];
static unsigned short poshash(void){unsigned short h=side;for(int s=0;s<64;s++)if(bd[s])h^=zb[bd[s]][s];return h;}
/* What a ply keeps: from, to, captured + castling rights, depth/check/count/stage, alpha. Beta is minus the
 * parent's alpha at the time, or alpha + 1 (a null window): here simply an argument. Fail-hard. */
static int minvic(int ev,int al){int w=1;while(w<6&&ev+pv[w]/2+Delta<=al)w++;return w;}
static int rep1,rootf,roott;static const int RK[7]={0,1,2,2,3,4,5};static int pvf,pvt;static int drawv(void){return clip((-root0)>>1);}
static int search(int ply,int d,int al,int be,int nul){(void)nul;
 nodes++;E(eNODE,1);if(cyc>limit&&ply)stop=1;if(stop)return 0;if(ply>maxply)maxply=ply;
 int me=side,chk=attacked(ks[me],me^1);curchk=chk;
 if(ply==1&&RepM&&rep1){int v=(me?-drawv():drawv());return v<al?al:v>be?be:v;}
 if(chk&&d<=0)d=1;if(ply>=FullP)d=0;
 if(ply==1&&Rep&&(!RepA||(me?root0:-root0)>RepA-1)){unsigned short h=poshash();for(int i=nrh>Rep?nrh-Rep:0;i<nrh;i++)if(!((rh[i]^h)&((1<<RepB)-1))){int v=(me?-drawv():drawv());return v<al?al:v>be?be:v;}}
 int evb=eval(),ev=evb;nev++;
 if(d<=0&&XE&&evb+XL>=al&&evb-XL<=be){nex++;cyc+=XC;ev=evalx(extra()>>1);}   /* only where it can decide whether to stand pat */
 if(d<=0){if(ev>=be)return be;if(ev>al)al=ev;if(ply>=MAXP)return al;}
 else if(ply&&!chk&&d<=2&&ev-Rfp*d>=be)return be;
 int q=d<=0,k=1000,f=-1,t=-1,cnt=0;Undo u;
 if(!ply&&pvf>=0){rep1=pvf==repf&&pvt==rept;make(pvf,pvt,0,&u);cnt=1;int v=-search(1,d-1,-be,-al,1);unmake(&u);if(stop)return 0;if(v>al){al=v;rootf=pvf;roott=pvt;}}
 while(thr=q?minvic(evb,al):1,nextcap(&k,&f,&t)){if(!ply&&f==pvf&&t==pvt)continue;int vic=k>>3,w=vic==6?1:vic;
  if(q&&!(vic==6)){C(30);int a=7-(k&7);if(See&&a!=KING&&RK[a]>RK[w]&&pawn_guard(t))continue;}
  if(!ply)rep1=0;make(f,t,0,&u);if(attacked(ks[me],me^1)){unmake(&u);continue;}if(cnt<3)cnt++;
  int v=-search(ply+1,d-1,-be,-al,1);unmake(&u);if(stop)return 0;
  if(v>al){if(v>=be)return be;al=v;if(!ply)rootf=f,roott=t;}}
 if(q)return al;
 int fut=ply&&!chk&&d<=2&&evb+(d==1?Fut1:Fut2)<=al;if(fut&&cnt)return al;
 int kf=killf[ply],kt=killt[ply],st=0,qp=0;f=t=-1;
 for(;;){if(Kill&&!st&&ply){st=1;if(ply>KillP)continue;if(kf<0||!pseudoquiet(kf,kt))continue;f=kf;t=kt;}
  else if(K2&&ply==1&&st==1&&k2f>=0&&pseudoquiet(k2f,k2t)){st=5;f=k2f;t=k2t;}
  else{if(st==1||st==5){st=2;f=t=-1;}qpass=qp;if(!nextquiet(&f,&t)){if(QOrd&&!qp){qp=1;f=t=-1;continue;}break;}if(Kill&&ply?(ply<=KillP&&kf>=0&&f==kf&&t==kt)||(K2&&ply==1&&f==k2f&&t==k2t):f==pvf&&t==pvt)continue;}
  int sf=f,sto=t;if(!ply)rep1=f==repf&&t==rept;make(f,t,0,&u);if(attacked(ks[me],me^1)){unmake(&u);continue;}
  int late=cnt>=Lmr;if(cnt<3)cnt++;if(fut){unmake(&u);return al;}
  int r=Lmr&&ply&&d>=3&&late&&!chk,v;
  if(cnt==1)v=-search(ply+1,d-1,-be,-al,1);
  else{v=-search(ply+1,d-1-r,-al-1,-al,1);if(!stop&&v>al&&(r||be>al+1))v=-search(ply+1,d-1,-be,-al,1);}
  unmake(&u);if(stop)return 0;
  if(v>al){if(v>=be){if(ply==1&&(sf!=killf[1]||sto!=killt[1]))k2f=killf[1],k2t=killt[1];killf[ply]=sf;killt[ply]=sto;return be;}al=v;if(!ply)rootf=sf,roott=sto;}}
 if(!cnt){int v=chk?-MATE+ply:(me?-drawv():drawv());return v<al?al:v>be?be:v;}
 return al;}
/* the root: the best move first */
static long cleft;static int cmoves;static long soft;
static int rl[256][3],nr;static int rcb(int f,int t,int q){(void)q;rl[nr][0]=f;rl[nr++][1]=t;return 0;}
static void go(int clock){if(clock){if(!cmoves){cmoves=60;cleft+=600L*1193182;}long sh=cleft/(cmoves<Hor?cmoves:Hor);soft=sh/100*Soft;limit=sh/10*Hard;{long m=cleft-900000L*cmoves;if(limit>m)limit=m;if(limit<600000)limit=600000;if(soft>limit)soft=limit;}soft=soft*CycPct/100;limit=limit*CycPct/100;}else soft=limit/2;
 setup_eval();root0=score;cyc=0;nodes=0;stop=0;maxply=0;pvf=-1;for(int i=0;i<32;i++)killf[i]=-1;k2f=-1;rootf=-1;
 for(int d=1;d<=MaxD;d++){rootf=-1;int al=search(0,d,-MATE,MATE,1),chg=pvf!=rootf||pvt!=roott;if(rootf>=0)pvf=rootf,pvt=roott;else if(!stop)break;
  if(!stop)printf("info depth %d score cp %d nodes %ld pv %c%c%c%c string cycles %ld maxply %d\n",d,al*8,nodes,'a'+(pvf&7),'1'+(pvf>>3),'a'+(pvt&7),'1'+(pvt>>3),cyc,maxply);
  if(stop||cyc>(chg&&d>1?soft+soft*Chg/100:soft)||al>110)break;}
 if(clock){cleft-=cyc*100/CycPct+300000;cmoves--;if(cleft<0)puts("info string TIME");}
 if(pvf>=0)printf("info string extra %ld of %ld evals\n",nex,nev);if(pvf>=0)printf("info string nodes %ld cycles %ld per %ld\nbestmove %c%c%c%c%s\n",nodes,cyc,cyc/(nodes+1),'a'+(pvf&7),'1'+(pvf>>3),'a'+(pvt&7),'1'+(pvt>>3),TY(bd[pvf])==PAWN&&(pvt>=56||pvt<8)?"q":"");else puts("bestmove 0000");fflush(stdout);}
static long perft(int d){if(!d){int o=score;score=0;for(int s=0;s<64;s++)if(bd[s])add(bd[s],s);if(o!=score)printf("score off\n");score=o;return 1;}static int L[8][256][2];static int N[8];static int D;D=d;(void)D;
 int n=0;int me=side;long r=0;{nr=0;scan(1,1,rcb);n=nr;for(int i=0;i<n;i++)L[d][i][0]=rl[i][0],L[d][i][1]=rl[i][1];}N[d]=n;
 for(int i=0;i<n;i++){int f=L[d][i][0],t=L[d][i][1],pr=TY(bd[f])==PAWN&&(t>=56||t<8);for(int q=pr?2:0;q<=(pr?5:0);q++){Undo u;make(f,t,q,&u);if(!attacked(ks[me],me^1))r+=perft(d-1);unmake(&u);}}return r;}
static void fen(char*s){memset(bd,0,64);int q=56;for(;*s!=' ';s++){if(*s=='/')q-=16;else if(*s<'9')q+=*s-'0';else{int c=*s>='a';bd[q++]=(int)(strchr(" pnbrqk",*s|32)-" pnbrqk")|c<<3;}}
 s++;side=*s=='b';s+=2;castle=0;for(;*s&&*s!=' ';s++)castle|=*s=='K'?1:*s=='Q'?2:*s=='k'?4:*s=='q'?8:0;ep=-1;if(*s&&s[1]>='a'&&s[1]<='h')ep=s[1]-'a'+(s[2]-'1')*8;nrh=0;repf=-1;setup_eval();}
static void position(char*b){char*m=strstr(b," moves ");if(m)*m=0;fen(b[9]=='s'?(char*)"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -":b+13);
   int H[3][3]={{0}};static u8 who[64];if(m)for(char*p=strtok(m+7," ");p;p=strtok(0," ")){Undo u;int f=p[0]-'a'+(p[1]-'1')*8,t=p[2]-'a'+(p[3]-'1')*8;int irr=TY(bd[f])==PAWN||bd[t];if(irr)nrh=0;make(f,t,p[4]?(int)(strchr(" pnbrqk",p[4])-" pnbrqk"):0,&u);if(nrh==64){memmove(rh,rh+1,63*sizeof*rh);memmove(who,who+1,63);nrh=63;}rh[nrh++]=poshash();who[nrh-1]=side;for(int i=0;i<2;i++)memcpy(H[i],H[i+1],sizeof H[0]);H[2][0]=f;H[2][1]=t;H[2][2]=irr;}
   {int k=0;for(int i=0;i<nrh;i++)if(who[i]!=side)rh[k++]=rh[i];nrh=k;}
   repf=-1;if(m&&H[0][0]==H[2][1]&&H[0][1]==H[2][0]&&H[0][0]!=H[0][1]&&!H[0][2]&&!H[1][2]&&!H[2][2])repf=H[1][1],rept=H[1][0];}
#ifndef NOMAIN
int main(int ac,char**av){static char b[65536];init();srand(7);for(int i=0;i<1024;i++)zb[i/64][i%64]=rand()>>7;
 for(int i=1;i<ac;i++){char*e=strchr(av[i],'=');if(e)for(unsigned j=0;j<sizeof prm/sizeof*prm;j++)if(!strncmp(prm[j].n,av[i],e-av[i])&&!prm[j].n[e-av[i]])*prm[j].p=atoi(e+1);}
 if(ac>1&&!strcmp(av[1],"dump")){for(int k=0;k<45;k++)for(int t=0;t<6;t++)for(int s=0;s<64;s++){int v=PST[k][t][s]+(t==5?600:0);v=(v+Unit/2)/Unit;printf("%d ",v<0?0:v>255?255:v);}puts("");
  for(int b=0;b<5;b++){for(int i=0;i<13;i++)printf("%d ",EXT[b][i]>=0?(EXT[b][i]+Unit/2)/Unit:-((-EXT[b][i]+Unit/2)/Unit));printf("%d ",TEMPO[b]/Unit/2);
   for(int t=1;t<6;t++){long a=0;for(int k=b*9;k<b*9+9;k++)for(int s=8;s<56;s++)a+=PST[k][t-1][s];printf("%d ",(int)(a/(9*48*Unit)));}puts("");}
  printf("%d %d %d %d\n",Rfp,Fut1,Fut2,Delta);return 0;}
 long mc=11930000;
 fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -");
 while(fgets(b,sizeof b,stdin)){b[strcspn(b,"\n")]=0;
  if(!strcmp(b,"uci")){puts("id name VCS model");printf("option name Fut1 type spin default %d min 4 max 60\n",Fut1);printf("option name Fut2 type spin default %d min 10 max 90\n",Fut2);printf("option name Rfp type spin default %d min 4 max 50\n",Rfp);printf("option name Delta type spin default %d min -10 max 45\n",Delta);printf("option name Hor type spin default %d min 20 max 60\n",Hor);printf("option name Soft type spin default %d min 15 max 120\n",Soft);printf("option name Hard type spin default %d min 8 max 90\n",Hard);puts("uciok");}else if(!strcmp(b,"isready"))puts("readyok");else if(!strcmp(b,"quit"))break;
  else if(!strncmp(b,"setoption name ",15)){char*v=strstr(b," value ");if(v){*v=0;for(unsigned j=0;j<sizeof prm/sizeof*prm;j++)if(!strcmp(prm[j].n,b+15))*prm[j].p=atoi(v+7);}}
  else if(!strncmp(b,"position ",9))position(b);
  else if(!strncmp(b,"perft ",6)){printf("%ld\n",perft(atoi(b+6)));}
  else if(!strncmp(b,"go",2)){long x=mc;char*p=strstr(b,"cycles ");if(p)x=atol(p+7);p=strstr(b,"nodes ");if(p)x=atol(p+6)*1000;limit=x*CycPct/100;p=strstr(b,"depth ");MaxD=p?atoi(p+6):6;if(p)limit=1L<<50;go(!p&&((!strstr(b,"cycles ")&&!strstr(b,"nodes "))||strstr(b,"nodes 7777")));}else if(!strcmp(b,"ucinewgame"))cleft=cmoves=0;
  fflush(stdout);}
}
#endif
