/* CHEKMO-II (John Comeau, DEC, PDP-8, 1970s) as a UCI engine: its own code on a PDP-8/E, time counted. usage: chekmo_uci CHEKMO.BN MODE   MODE 1 blitz, 2 thoughtful */
#include "pdp8.h"
#include "pos.h"
static W img[4096]; static int mode;
static void dead(const char*s){printf("info string STOPPED %s: %s\n",s,on>200?out+on-200:out);fflush(stdout);exit(1);}
/* runs until it waits for input: nothing printed or read for a while, and the last thing printed is a prompt */
static void prompt(long long lim){long long q=steps,t0=steps;int o=on;for(;;){step();if(on!=o)o=on,q=steps;if(halted||steps-t0>lim)return;if(steps-q>160000&&on>1&&ip==iq&&!kf&&(out[on-1]=='>'||(on>2&&out[on-2]=='?')))return;}}
static void type(const char*s){for(;*s;s++){in[iq++]=*s;}in[iq++]='\r';}
static void cmd(const char*s){int o=on;type(s);prompt(20000000);if(halted)dead("halt");char*r=out+o;if(strstr(r,"\n?")||strstr(r,"1?")||strstr(r,"2?")||strstr(r,"3?")||strstr(r,"4?"))dead(s);}
static void go(void){memcpy(M,img,sizeof M);AC=L=MQ=ion=kf=tf=tcnt=halted=0;kie=1;T=steps=0;ip=iq=on=0;out[0]=0;PC=0200;prompt(20000000);
 cmd("IP");for(int r=7;r>=0;r--){char l[40]="";int e=0;for(int f=0;f<=8;f++){char p=f<8?pc[r*8+f]:'.';if(!p){e++;continue;}if(e)sprintf(l+strlen(l),"%d",e),e=0;if(p!='.')sprintf(l+strlen(l),"%c%c",p>='a'?'B':'W',p&~32);}cmd(l);}
 int s0=stm;if(stm)cmd("SK");
 for(char*m=mvpart?strtok(mvpart," "):0;m;m=strtok(0," ")){char l[12];int f=m[0]-97+8*(m[1]-49);if((pc[f]|32)=='k'&&abs(m[0]-m[2])==2)strcpy(l,m[2]=='g'?"O-O":"O-O-O");else{sprintf(l,"%c%c-%c%c",m[0]-32,m[1],m[2]-32,m[3]);if(m[4])sprintf(l+5,"=%c",m[4]-32);}cmd(l);applymv(m);}
 cmd(mode==1?"BM":"TM");type("MV");while(ip<iq)step();while(kf)step();int o=on;long long t0=T,s=steps;
 for(;;){step();char*p=out+o;while(*p=='\r'||*p=='\n')p++;if(*p&&strchr(p,'\r')){memmove(out,p,strlen(p)+1);break;}if(*p&&strpbrk(p," ")&&strlen(p)>6){memmove(out,p,strlen(p)+1);break;}if(halted||steps-s>40000000000LL)dead("no move");}
 printf("info depth %d string cycles %lld seconds %.1f\n",mode,(T-t0),(T-t0)/1e7);
 if(!strncmp(out,"I RES",5)){puts("bestmove resign");return;}
 if(!strncmp(out,"O-O-O",5))puts(stm?"bestmove e8c8":"bestmove e1c1");else if(!strncmp(out,"O-O",3))puts(stm?"bestmove e8g8":"bestmove e1g1");
 else{char*e=strchr(out,'=');if(out[0]<'A'||out[0]>'H'||out[1]<'1'||out[1]>'8'||out[3]<'A'||out[3]>'H')dead("odd move");printf("bestmove %c%c%c%c",out[0]+32,out[1],out[3]+32,out[4]);if(e&&e-out<7)putchar(e[1]+32);puts("");}}
int main(int c,char**v){if(ldbin(v[1])<3000)return 1;memcpy(img,M,sizeof M);mode=atoi(v[2]);static char b[65536];setvbuf(stdout,0,_IOLBF,0);
 while(fgets(b,sizeof b,stdin)){b[strcspn(b,"\n")]=0;if(!strcmp(b,"uci"))puts("id name CHEKMO-II\nuciok");else if(!strcmp(b,"isready"))puts("readyok");else if(!strcmp(b,"quit"))break;else if(!strncmp(b,"position ",9))position(b);else if(!strncmp(b,"go",2))go();}}
