/* a PDP-8/E with 4K, a teletype and the interrupt; time in units of 0.1 us (fetch, defer 1.2; execute 1.4) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned short W; static W M[4096]; static int PC,AC,L,MQ,ion,iond,kf,tf,tcnt,kie=1,halted; static long long T,steps; static char in[70000]; static int ip,iq; static char out[1<<20]; static int on; static int kb;
static int ldbin(const char*n){FILE*f=fopen(n,"rb");if(!f)return -1;static unsigned char d[100000];int k=fread(d,1,sizeof d,f),i=0,rub=0,a=0,sum=0,cnt=0,last=-1,la=0,ls=0;fclose(f);
 while(i<k&&d[i]!=0200)i++;while(i<k&&d[i]==0200)i++;
 for(;i<k;i++){int c=d[i];if(c==0377){rub^=1;continue;}if(rub)continue;if(c==0200)break;if((c&0300)==0300)continue;int c2=d[++i];int w=(c&077)<<6|(c2&077);
  if(last>=0){sum+=ls;if(!(la&010000)){M[a++&4095]=last;cnt++;}else a=last;}last=w;la=c&0100?010000:0;ls=c+c2;}
 if((sum&07777)!=last){printf("checksum %04o, tape %04o\n",sum&07777,last);return -1;}return cnt;}
static int ea(int i){int a=i&0177;if(i&0200)a|=(PC-1)&07600;if(i&0400){T+=12;if(a>=010&&a<=017)M[a]=(M[a]+1)&4095,T+=2;a=M[a];}return a;}
static void step(void){steps++;if(tcnt&&!--tcnt)tf=1;static long long quiet;static int lo,lp;if(on!=lo||ip!=lp)lo=on,lp=ip,quiet=steps;if(!kf&&ip<iq&&steps-quiet>(on&&strchr(" \n\r>",out[on-1])?150000:3000)){kf=1;kb=in[ip++]|0200;}
 if(ion&&!iond&&((kf&&kie)||tf)){M[0]=PC;PC=1;ion=0;T+=26;}if(iond)iond--;
 int i=M[PC];PC=(PC+1)&4095;T+=12;int a,r;
 switch(i>>9){case 0:a=ea(i);T+=14;AC&=M[a];break;case 1:a=ea(i);T+=14;r=AC+M[a];if(r>4095)L^=1;AC=r&4095;break;case 2:a=ea(i);T+=14;M[a]=(M[a]+1)&4095;if(!M[a])PC=(PC+1)&4095;break;
 case 3:a=ea(i);T+=14;M[a]=AC;AC=0;break;case 4:a=ea(i);T+=14;M[a]=PC;PC=(a+1)&4095;break;case 5:PC=ea(i);break;
 case 6:switch(i){case 06001:ion=1;iond=1;break;case 06002:ion=0;break;case 06000:if(ion)PC=(PC+1)&4095;ion=0;break;case 06003:if((kf&&kie)||tf)PC=(PC+1)&4095;break;case 06007:AC=L=0;kf=tf=0;ion=0;kie=1;break;
  case 06030:kf=0;break;case 06031:if(kf)PC=(PC+1)&4095;break;case 06032:AC=0;kf=0;break;case 06034:AC|=kb;break;case 06035:kie=AC&1;break;case 06036:AC=kb;kf=0;break;
  case 06040:tf=1;break;case 06041:if(tf)PC=(PC+1)&4095;break;case 06042:tf=0;break;case 06044:case 06046:if(i==06046)tf=0;tcnt=60;if(on<(1<<20)-1){char c=AC&0177;if(c)out[on++]=c,out[on]=0;}break;
  default:break;}break;
 case 7:if(!(i&0400)){if(i&0200)AC=0;if(i&0100)L=0;if(i&040)AC^=4095;if(i&020)L^=1;if(i&1){AC++;if(AC>4095)AC=0,L^=1;}
   int n=i&2?2:1;if((i&016)==2)AC=(AC>>6|AC<<6)&4095;else for(;n;n--){if(i&010){int b=AC&1;AC=AC>>1|L<<11;L=b;}else if(i&4){int b=AC>>11;AC=(AC<<1|L)&4095;L=b;}}}
  else if(!(i&1)){int s=((i&0100)&&(AC&04000))||((i&040)&&!AC)||((i&020)&&L);if(i&010)s=!s;if(i&0200)AC=0;if(s)PC=(PC+1)&4095;if(i&4)AC|=0;if(i&2)halted=1;}
  else{if(i&0200)AC=0;int q=MQ;if(i&020)MQ=AC,AC=0;if(i&0100)AC|=q;}}}
