/* a board from a UCI position command: pc[64], a1=0, letters as in FEN, 0 empty; stm 0 White */
static char pc[64]; static int stm;
static void applymv(const char*m){int f=(m[0]-'a')+8*(m[1]-'1'),t=(m[2]-'a')+8*(m[3]-'1');char p=pc[f];
 if((p|32)=='p'&&(f&7)!=(t&7)&&!pc[t])pc[(f&56)|(t&7)]=0;
 if((p|32)=='k'&&abs((f&7)-(t&7))==2){int r=f&56;if((t&7)==6)pc[r+5]=pc[r+7],pc[r+7]=0;else pc[r+3]=pc[r],pc[r]=0;}
 pc[t]=p;pc[f]=0;if(m[4]&&m[4]!=' '&&strchr("qrbn",m[4]))pc[t]=stm?m[4]:m[4]-32;stm^=1;}
static char fenpart[200]; static char*mvpart;
static void position(char*b){mvpart=strstr(b," moves ");if(mvpart)*mvpart=0,mvpart+=7;char*f=strstr(b,"fen ");strncpy(fenpart,f?f+4:"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",199);
 memset(pc,0,64);int q=56;char*s=fenpart;for(;*s&&*s!=' ';s++){if(*s=='/')q-=16;else if(*s<='8')q+=*s-'0';else pc[q++]=*s;}stm=s[1]=='b';}
