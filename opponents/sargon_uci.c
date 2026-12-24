/* Sargon (Dan and Kathe Spracklen, 1978) as a UCI engine: its own Z80 machine code, read from an assembler listing that
   is not part of this project, on a Z80 that counts clock cycles. The board goes into its memory, then FNDMOV is called.
     sargon_uci LISTING LEVEL [V=1]        LEVEL = Sargon's look-ahead in plies, 1-6 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef unsigned char u8; typedef unsigned short u16;
static u8 M[65536],img[65536],A,F,r[8],A2,F2,q[8],IXH,IXL,IYH,IYL,Rr; /* r: B C D E H L - - */
static u16 PC,SP; static long long T; static int bad;
enum{FC=1,FN=2,FP=4,FZ=64,FS=128};
#define W(a) (M[(u16)(a)]|M[(u16)((a)+1)]<<8)
static void wr(u16 a,int v){M[a]=v;} static void ww(u16 a,int v){wr(a,v);wr(a+1,v>>8);}
static int sz(int v){v&=255;return (v?0:FZ)|(v&FS);} static int par(int v){v&=255;v^=v>>4;v^=v>>2;v^=v>>1;return v&1?0:FP;}
static void push(int v){SP-=2;ww(SP,v);} static int pop(void){int v=W(SP);SP+=2;return v;}
static int px; /* 0 HL, 1 IX, 2 IY */
static int hl(void){return px==0?r[4]<<8|r[5]:px==1?IXH<<8|IXL:IYH<<8|IYL;}
static void shl(int v){if(px==0){r[4]=v>>8;r[5]=v;}else if(px==1){IXH=v>>8;IXL=v;}else{IYH=v>>8;IYL=v;}}
static int rp(int i){return i==3?SP:i==2?hl():r[i*2]<<8|r[i*2+1];}
static void srp(int i,int v){if(i==3)SP=v;else if(i==2)shl(v);else{r[i*2]=v>>8;r[i*2+1]=v;}}
static u16 ea; static void addr(int t){if(px){ea=hl()+(signed char)M[PC++];T+=t;}else ea=hl();}
static int get(int i){return i==6?M[ea]:i==7?A:px&&(i==4||i==5)?(bad=3,0):r[i];}
static void set(int i,int v){if(i==6)wr(ea,v);else if(i==7)A=v;else if(px&&(i==4||i==5))bad=3;else r[i]=v;}
static int cc(int i){static const u8 m[4]={FZ,FC,FP,FS};return !!(F&m[i>>1])==(i&1);}
static void alu(int o,int v){int c=F&FC,x;switch(o){
 case 0:case 1:x=A+v+(o?c:0);F=sz(x)|(x>255?FC:0)|((~(A^v)&(A^x)&128)?FP:0);A=x;break;
 case 2:case 3:case 7:x=A-v-(o==3?c:0);F=sz(x)|(x<0?FC:0)|(((A^v)&(A^x)&128)?FP:0)|FN;if(o!=7)A=x;break;
 case 4:A&=v;F=sz(A)|par(A);break; case 5:A^=v;F=sz(A)|par(A);break; case 6:A|=v;F=sz(A)|par(A);break;}}
static int shift(int o,int v){int c=F&FC,x,n;switch(o){case 0:n=v>>7;x=v<<1|n;break;case 1:n=v&1;x=v>>1|n<<7;break;case 2:n=v>>7;x=v<<1|c;break;case 3:n=v&1;x=v>>1|c<<7;break;
 case 4:n=v>>7;x=v<<1;break;case 5:n=v&1;x=v>>1|(v&128);break;case 7:n=v&1;x=v>>1;break;default:bad=4;return v;}
 x&=255;F=sz(x)|par(x)|n;return x;}
static void step(void){int o=M[PC++];px=0;Rr=(Rr&128)|((Rr+1)&127);
 while(o==0xDD||o==0xFD){px=o==0xDD?1:2;T+=4;o=M[PC++];Rr=(Rr&128)|((Rr+1)&127);}
 int y=o>>3&7,z=o&7,p=y>>1,x,v;
 if(o==0xCB){if(px)ea=hl()+(signed char)M[PC++];else ea=hl();o=M[PC++];y=o>>3&7;z=o&7;if(px&&z!=6){bad=5;return;}v=get(z);int g=o>>6;
  if(g==1){F=(F&FC)|((v>>y&1)?(y==7?FS:0):FZ|FP);T+=px?16:z==6?12:8;return;}
  v=g==0?shift(y,v):g==2?v&~(1<<y):v|1<<y;set(z,v);T+=px?19:z==6?15:8;return;}
 if(o==0xED){if(px){bad=6;return;}o=M[PC++];p=o>>4&3;ea=hl();switch(o){
  case 0x42:case 0x52:case 0x62:case 0x72:{int a=hl(),b=rp(p);x=a-b-(F&FC);F=((x&65535)?0:FZ)|(x>>8&FS)|(x<0?FC:0)|(((a^b)&(a^x)&32768)?FP:0)|FN;shl(x&65535);T+=15;return;}
  case 0x43:case 0x53:case 0x63:case 0x73:ww(W(PC),rp(p));PC+=2;T+=20;return;
  case 0x4B:case 0x5B:case 0x6B:case 0x7B:srp(p,W(W(PC)));PC+=2;T+=20;return;
  case 0x44:v=A;A=0;alu(2,v);T+=8;return;
  case 0x5F:A=Rr;F=(F&FC)|sz(A);T+=9;return;
  case 0x67:v=M[ea];wr(ea,A<<4|v>>4);A=(A&0xF0)|(v&15);F=(F&FC)|sz(A)|par(A);T+=18;return;
  case 0x6F:v=M[ea];wr(ea,v<<4|(A&15));A=(A&0xF0)|v>>4;F=(F&FC)|sz(A)|par(A);T+=18;return;
  case 0xA0:case 0xB0:{int d=rp(1),b=(rp(0)-1)&65535;wr(d,M[ea]);srp(1,d+1);shl(ea+1);srp(0,b);F=(F&(FC|FZ|FS))|(b?FP:0);T+=16;if(o==0xB0&&b){PC-=2;T+=5;}return;}
  case 0xA1:case 0xB1:{int b=(rp(0)-1)&65535;x=A-M[ea];shl(ea+1);srp(0,b);F=(F&FC)|sz(x)|(b?FP:0)|FN;T+=16;if(o==0xB1&&b&&(x&255)){PC-=2;T+=5;}return;}
  default:bad=0xED00|o;return;}}
 switch(o>>6){
 case 0:switch(z){
  case 0:if(y==0){T+=4;return;}if(y==1){v=A;A=A2;A2=v;v=F;F=F2;F2=v;T+=4;return;}
   v=(signed char)M[PC++];if(y==2){if(--r[0]){PC+=v;T+=13;}else T+=8;}else if(y==3||cc(y-4)){PC+=v;T+=12;}else T+=7;return;
  case 1:if(y&1){int a=hl(),b=rp(p);x=a+b;F=(F&(FZ|FS|FP))|(x>65535?FC:0);shl(x&65535);T+=11;}else{srp(p,W(PC));PC+=2;T+=10;}return;
  case 2:switch(y){case 0:wr(rp(0),A);T+=7;return;case 1:A=M[rp(0)];T+=7;return;case 2:wr(rp(1),A);T+=7;return;case 3:A=M[rp(1)];T+=7;return;
   case 4:ww(W(PC),hl());PC+=2;T+=16;return;case 5:shl(W(W(PC)));PC+=2;T+=16;return;case 6:wr(W(PC),A);PC+=2;T+=13;return;case 7:A=M[W(PC)];PC+=2;T+=13;return;}
  case 3:srp(p,(rp(p)+(y&1?-1:1))&65535);T+=6;return;
  case 4:case 5:if(y==6)addr(8);x=get(y);v=z==4?x+1:x-1;F=(F&FC)|sz(v)|((z==4?x==127:x==128)?FP:0)|(z==5?FN:0);set(y,v);T+=y==6?11:4;return;
  case 6:if(y==6)addr(5);set(y,M[PC++]);T+=y==6?10:7;return;
  case 7:T+=4;switch(y){case 0:v=A>>7;A=A<<1|v;break;case 1:v=A&1;A=A>>1|v<<7;break;case 2:v=A>>7;A=A<<1|(F&FC);break;case 3:v=A&1;A=A>>1|(F&FC)<<7;break;
   case 5:A=~A;return;case 6:v=1;break;case 7:v=!(F&FC);break;default:bad=7;return;}F=(F&(FZ|FS|FP))|v;return;}
 case 1:if(o==0x76){bad=8;return;}
  if(y==6||z==6){addr(8);int s=px;if(z==6){v=M[ea];px=0;set(y,v);}else{px=0;wr(ea,get(z));}px=s;T+=7;return;}set(y,get(z));T+=4;return;
 case 2:if(z==6)addr(8);alu(y,get(z));T+=z==6?7:4;return;
 case 3:switch(z){
  case 0:if(cc(y)){PC=pop();T+=11;}else T+=5;return;
  case 1:if(!(y&1)){v=pop();if(p==3){A=v>>8;F=v;}else srp(p,v);T+=10;return;}
   if(p==0){PC=pop();T+=10;}else if(p==1){u8 t[8];memcpy(t,r,8);memcpy(r,q,8);memcpy(q,t,8);T+=4;}else if(p==2){PC=hl();T+=4;}else{SP=hl();T+=6;}return;
  case 2:v=W(PC);PC+=2;if(cc(y))PC=v;T+=10;return;
  case 3:if(y==0){PC=W(PC);T+=10;}else if(y==4){v=W(SP);ww(SP,hl());shl(v);T+=19;}else if(y==5){px=0;v=hl();shl(rp(1));srp(1,v);T+=4;}else bad=9;return;
  case 4:v=W(PC);PC+=2;if(cc(y)){push(PC);PC=v;T+=17;}else T+=10;return;
  case 5:if(!(y&1)){push(p==3?A<<8|F:rp(p));T+=11;}else if(y==1){v=W(PC);PC+=2;push(PC);PC=v;T+=17;}else bad=10;return;
  case 6:alu(y,M[PC++]);T+=7;return;
  case 7:bad=0x100|o;return;}}
}
/* ---- the listing: machine code and labels ---- */
static struct{char n[16];int v;}sy[2000];static int nsy;
static int S(const char*n){for(int i=0;i<nsy;i++)if(!strcasecmp(sy[i].n,n))return sy[i].v;fprintf(stderr,"no label %s\n",n);exit(1);}
static int hx(int c){return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:-1;}
static void load(const char*fn){FILE*f=fopen(fn,"r");if(!f){perror(fn);exit(1);}char b[1000];int a=-1;
 while(fgets(b,sizeof b,f)){char*s=b;int v,k;char n[40];
  if(sscanf(b,"%39[a-z0-9_] = %x%n",n,&v,&k)==2||(sscanf(b,"%39[a-z0-9_] %x%n",n,&v,&k)==2&&b[0]>='a'&&b[0]<='z')){if(nsy<2000&&strlen(n)<16){strcpy(sy[nsy].n,n);sy[nsy++].v=v;}continue;}
  char*t=strchr(b,'\t');if(!strncmp(b,"\t      ",7)&&hx(b[7])>=0)s=b+7;                /* more bytes of the line before */
  else if(t&&strchr(b,':')&&strchr(b,':')<t&&hx(t[1])>=0&&hx(t[2])>=0&&hx(t[3])>=0&&hx(t[4])>=0&&t[5]==' '){a=hx(t[1])<<12|hx(t[2])<<8|hx(t[3])<<4|hx(t[4]);s=t+7;}
  else continue;
  while(hx(s[0])>=0&&hx(s[1])>=0){if(a<0x180||a>0x2ff)img[a]=hx(s[0])<<4|hx(s[1]);a++;s+=2;}}  /* 180-2FF: pictures of the pieces, under the stack */
 fclose(f);}
/* ---- the game ---- */
static u8 bd[120];static int stm,mvno,lf,lt,lfirst,level,pmax,seen,verb,book1;
static int sq(const char*s){return 21+s[0]-'a'+10*(s[1]-'1');}
static void fen(char*p){memset(bd,255,120);for(int i=0;i<64;i++)bd[21+i%8+i/8*10]=0;int k=7,f=0;
 for(;*p&&*p!=' ';p++){if(*p=='/'){k--;f=0;}else if(*p<='8'&&*p>='1')f+=*p-'0';else{int c=*p>='a',t=strchr(" pnbrqk",*p|32)-" pnbrqk",b=k*10+21+f,home=c?7:0;
   int moved=t==1?k!=(c?6:1):k!=home||(t==2&&f!=1&&f!=6)||(t==3&&f!=2&&f!=5)||(t==5&&f!=3)||t==4||t==6;bd[b]=t|(c?128:0)|(moved?8:0);f++;}}
 while(*p==' ')p++;stm=*p=='b';p++;while(*p==' ')p++;
 for(;*p&&*p!=' ';p++){int c=*p>='a',o=c?70:0;if(*p=='-')continue;bd[25+o]&=~8;bd[((*p|32)=='k'?28:21)+o]&=~8;}
 for(int c=0;c<2;c++)for(int f=2;f<8;f+=4){u8*b=bd+21+f+c*70;if((*b&7)==6&&(bd[25+c*70]&7)!=6)*b|=16;}
 lf=lt=lfirst=0;while(*p==' ')p++;if(*p>='a'&&*p<='h'){int e=sq(p);lt=e+(stm?10:-10);lf=e-(stm?10:-10);lfirst=1;}
 while(*p&&*p!=' ')p++;int hm,fm;mvno=sscanf(p,"%d %d",&hm,&fm)==2?fm:2;}
static void mv(char*s){int f=sq(s),t=sq(s+2),p=bd[f];lfirst=!(p&8);lf=f;lt=t;
 if((p&7)==1&&(t-f)%10&&!bd[t])bd[f/10*10+t%10]=0;
 if((p&7)==6&&(t-f==2||f-t==2)){int a=t>f?t+1:t-2,b=(f+t)/2;bd[b]=bd[a]|8;bd[a]=0;p|=16;}
 bd[t]=p|8;bd[f]=0;if(s[4]>='a')bd[t]=(p&128)|8|(strchr(" pnbrqk",s[4])-" pnbrqk");if(stm)mvno++;stm^=1;}
static void go(void){memcpy(M,img,65536);int tb=S("TBASE");memcpy(M+S("BOARDA"),bd,120);
 for(int i=0;i<4;i++)M[S("POSK")+i]=0;
 for(int i=21;i<99;i++)if(bd[i]!=255){if((bd[i]&7)==6)M[S("POSK")+(bd[i]>>7)]=i;if((bd[i]&7)==5)M[S("POSQ")+(bd[i]>>7)]=i;}
 M[S("KOLOR")]=M[S("COLOR")]=stm?128:0;M[S("PLYMAX")]=pmax;M[S("MOVENO")]=book1?1:mvno<2?2:mvno>200?200:mvno;
 int e=S("MLIST")+1024;M[e+2]=lf;M[e+3]=lt;M[e+4]=lfirst?16:0;ww(S("MLPTRJ"),e);
 A=F=0;memset(r,0,8);Rr=rand();SP=S("STACK");push(0xFFFF);PC=S("FNDMOV");T=0;bad=0;int low=SP,ge=S("EVAL"),fe=S("FM35");long n=0;(void)tb;
 while(PC!=0xFFFF){if(PC==fe||PC==ge)n++;step();if(SP<low)low=SP;if(bad||T>400000000000LL){printf("info string STOPPED bad=%x pc=%04x\n",bad,PC);fflush(stdout);exit(1);}}
 int b=W(S("BESTM"));if(M[S("SCORE")+1]==255&&!book1)pmax=(signed char)M[S("PLYMAX")]<1?1:M[S("PLYMAX")];
 printf("info depth %d nodes %ld string cycles %lld score %d stack %04x\n",level,n,T,M[S("SCORE")+1],low);
 if(!b){puts("bestmove 0000");return;}int f=M[b+2],t=M[b+3];
 printf("bestmove %c%c%c%c%s\n",'a'+(f-21)%10,'1'+(f-21)/10,'a'+(t-21)%10,'1'+(t-21)/10,(bd[f]&7)==1&&(t>=91||t<29)?"q":"");}
int main(int ac,char**av){if(ac<3){fprintf(stderr,"sargon_uci LISTING LEVEL\n");return 1;}load(av[1]);level=pmax=atoi(av[2]);srand(time(0)^clock());
 static char b[65536];char st[]="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";fen(st);
 while(fgets(b,sizeof b,stdin)){b[strcspn(b,"\n")]=0;
  if(!strcmp(b,"uci"))printf("id name Sargon 1978 level %d\nuciok\n",level);else if(!strcmp(b,"isready"))puts("readyok");else if(!strcmp(b,"quit"))break;
  else if(!strcmp(b,"ucinewgame"))pmax=level;
  else if(!strncmp(b,"position ",9)){char*m=strstr(b," moves ");if(m)*m=0;int sp=!strncmp(b+9,"startpos",8),n=0;if(sp)fen(st);else fen(strstr(b,"fen ")+4);
   if(m)for(char*t=strtok(m+7," ");t;t=strtok(0," "))mv(t),n++;if(n<seen)pmax=level;seen=n;book1=sp&&n<2;}
  else if(!strncmp(b,"go",2))go();fflush(stdout);}}
