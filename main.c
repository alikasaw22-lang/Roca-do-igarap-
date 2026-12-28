/* Roca do Igarape - fazendinha paraense para GBA (modo 3, 240x160) */
typedef unsigned short u16; typedef unsigned char u8;
#ifdef HOST
static u16 VRAM[240*160]; static u16 io_disp, io_vc, io_key=0x3FF; static u8 SRAM[512];
#define DISP io_disp
#define VCOUNT io_vc
#define KEYS io_key
#else
#define VRAM ((volatile u16*)0x06000000)
#define SRAM ((volatile u8*)0x0E000000)
#define DISP (*(volatile u16*)0x04000000)
#define VCOUNT (*(volatile u16*)0x04000006)
#define KEYS (*(volatile u16*)0x04000130)
__attribute__((used)) const char save_id[]="SRAM_V113";
#endif
enum{KA=1,KB=2,SEL=4,START=8,RT=16,LF=32,UP=64,DN=128,R=256,L=512};
#define RGB(r,g,b) ((r)|((g)<<5)|((b)<<10))

static u16 cor(char c){switch(c){
 case 'k':return RGB(3,2,3); case 'w':return RGB(31,31,29); case 'g':return RGB(9,21,7);
 case 'G':return RGB(4,14,6); case 'l':return RGB(17,27,8); case 'm':return RGB(18,11,5);
 case 'M':return RGB(11,6,3); case 'y':return RGB(30,25,8); case 'r':return RGB(27,6,5);
 case 'b':return RGB(6,16,27); case 'c':return RGB(17,27,31); case 's':return RGB(30,21,15);
 case 'p':return RGB(12,4,14); case 'o':return RGB(30,15,3); default:return 0;}}

/* sprites 8x8, desenhados em dobro (16x16) */
static const char *HERO[8]={"..yyyy..",".yyyyyy.","yyrrrryy","..sksk..","..ssss..",".swwwws.","..bbbb..","..M..M.."};
static const char *CASA[8]={"...rr...","..rrrr..",".rrrrrr.","rrrrrrrr",".ccmmcc.",".ccMMcc.",".mmMMmm.",".M....M."};
static const char *FEIRA[8]={"rwrwrwrw","rwrwrwrw",".M....M.",".M.ss.M.",".Mos$oM.","mmmmmmmm","myoyrgym",".M....M."};
static const char *PALMA[8]={".GG..GG.","GllGGllG","G.GllG.G","..pmmp..",".pp.mpp.","....m...","....m...","...MMM.."};
static const char *BROTO[8]={"........","........","........","..l..l..","...ll...","...gg...","........","........"};
static const char *ICO[5][8]={
 {"..g.g...","...g....","...M....","..mmm...",".mmwmm..",".mwwwm..","..mmm...","........"}, /* mandioca */
 {"..G..G..",".GGGGGG.","..pppp..",".pppppp.",".pkppkp.","..pppp..","...pp...","........"}, /* acai */
 {"....g...","...gg...","..mmmm..",".mmmmmm.",".mMmmMm.",".mmmmmm.","..mmmm..","........"}, /* cupuacu */
 {"..y..y..",".yoy.yo.","..y..y..","..gggg..",".glgglg.","ggggggg.","..g..g..","........"}, /* jambu */
 {".....g..","....g...","..yyy...",".yyyyy..",".yoyyy..","..yyo...","...y....","........"}};/* pimenta */

static const char *NOME[5]={"MANDIOCA","ACAI","CUPUACU","JAMBU","PIMENTA"};
static const int CUSTO[5]={10,40,30,15,20},VENDA[5]={28,30,75,36,48},DIAS[5]={4,6,5,3,4};
static const char *FERR[5]={"MAO","ENXADA","REGADOR","SEMENTE","VARA"};

static const char *MAPA[9]={
 "H.T.......T.F~~","..............~",".::::::......~~",".::::::......~~",
 ".::::::..T..~~~",".::::::.....~~~","............~~~","T.........T.~~~","....T.......~~~"};

static struct{int magic,dinheiro,dia,energia,agua,ferr,sem,chuva,tacaca,meta,x,y,dx,dy;
 int colheita[5],semente[5],peixe; u8 solo[9][15],planta[9][15],idade[9][15],molhado[9][15];}G;
static unsigned rnd=12345; static int keys,antes,hit;

static void espera(void){
#ifndef HOST
 while(VCOUNT>=160); while(VCOUNT<160);
#endif
 antes=keys; keys=~KEYS&0x3FF; hit=keys&~antes; rnd=rnd*1103515245+12345+keys;}
static int sorte(int n){rnd=rnd*1103515245+12345; return (rnd>>16)%n;}

static void ret(int x,int y,int w,int h,u16 c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)VRAM[j*240+i]=c;}
static void spr(const char **s,int x,int y){for(int j=0;j<8;j++)for(int i=0;i<8;i++){char c=s[j][i];
 if(c!='.')ret(x+i*2,y+j*2,2,2,c=='$'?cor('r'):cor(c));}}

static const u16 AZ[26]={025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,
 065555,025552,065644,025563,065655,034216,072222,055557,055552,055775,055255,055222,071247};
static const u16 NUM[10]={075557,026227,061247,061216,055711,074616,034757,071222,075757,075716};
static int texto(int x,int y,const char *s,u16 c){for(;*s;s++,x+=4){int g=0;
 if(*s>='A'&&*s<='Z')g=AZ[*s-'A']; else if(*s>='0'&&*s<='9')g=NUM[*s-'0'];
 else if(*s==':')g=002020; else if(*s=='!')g=022202; else if(*s=='$')g=036236; else if(*s=='/')g=011244;
 for(int b=0;b<15;b++)if(g&(1<<(14-b)))VRAM[(y+b/3)*240+x+b%3]=c;} return x;}
static int num(int x,int y,int n,u16 c){char t[8];int i=7;t[7]=0;do{t[--i]='0'+n%10;n/=10;}while(n&&i);return texto(x,y,t+i,c);}

static void tile(int x,int y){
 int px=x*16,py=y*16+16; char t=MAPA[y][x];
 ret(px,py,16,16,cor('g'));
 for(int k=0;k<5;k++)ret(px+(x*7+k*5)%14,py+(y*5+k*7)%14,1,2,cor('l'));
 if(t=='~'){ret(px,py,16,16,cor('b'));ret(px+2,py+4,5,1,cor('c'));ret(px+8,py+11,5,1,cor('c'));}
 if(G.solo[y][x]){u16 f=cor(G.molhado[y][x]?'M':'m');ret(px+1,py+1,14,14,f);
  for(int k=3;k<14;k+=4)ret(px+2,py+k,12,1,cor(G.molhado[y][x]?'k':'M'));}
 int p=G.planta[y][x];
 if(p){if(G.idade[y][x]>=DIAS[p-1])spr(ICO[p-1],px,py);else{spr(BROTO,px,py);
   if(G.idade[y][x]*2>=DIAS[p-1])spr(BROTO,px,py-4);}}
 if(t=='H')spr(CASA,px,py); if(t=='F')spr(FEIRA,px,py); if(t=='T')spr(PALMA,px,py);
 if(x==G.x&&y==G.y){spr(HERO,px,py);}
}
static void hud(const char *msg){
 ret(0,0,240,16,cor('k'));
 int x=texto(2,2,"DIA ",cor('w'));num(x,2,G.dia,cor('w'));
 x=texto(44,2,"R$ ",cor('y'));num(x,2,G.dinheiro,cor('y'));
 x=texto(92,2,"FORCA ",cor('l'));num(x,2,G.energia,cor('l'));
 x=texto(140,2,FERR[G.ferr],cor('c'));
 if(G.ferr==2){x=texto(x+4,2,"",0);num(x,2,G.agua,cor('c'));}
 if(G.ferr==3){x=texto(x+4,2,NOME[G.sem],cor('c'));num(x+4,2,G.semente[G.sem],cor('c'));}
 texto(2,9,msg,cor('w'));
}
static void tudo(const char *m){for(int y=0;y<9;y++)for(int x=0;x<15;x++)tile(x,y);hud(m);}

static void salvar(void){u8 *p=(u8*)&G;G.magic=0xACA1;for(unsigned i=0;i<sizeof G;i++)SRAM[i]=p[i];}
static void novo(void){u8 *p=(u8*)&G;for(unsigned i=0;i<sizeof G;i++)p[i]=SRAM[i];
 if(G.magic==0xACA1)return; for(unsigned i=0;i<sizeof G;i++)p[i]=0;
 G.dinheiro=60;G.dia=1;G.energia=60;G.agua=8;G.x=1;G.y=1;G.dy=1;G.semente[0]=4;G.semente[3]=3;}

static int menu(const char *titulo,const char **it,int n){
 int c=0; for(;;){
  ret(30,24,180,128,cor('M'));ret(33,27,174,122,cor('k'));texto(40,32,titulo,cor('y'));
  for(int i=0;i<n;i++){texto(48,44+i*10,it[i],cor(i==c?'y':'w'));if(i==c)texto(40,44+i*10,"!",cor('r'));}
  do espera(); while(!hit);
  if(hit&UP)c=(c+n-1)%n; if(hit&DN)c=(c+1)%n; if(hit&KA)return c; if(hit&KB)return -1;}}

static const char *dormir(void){
 G.dia++; int inverno=((G.dia-1)/10)%2==0;
 G.chuva=sorte(100)<(inverno?60:15);
 for(int y=0;y<9;y++)for(int x=0;x<15;x++){
  if(G.planta[y][x]&&G.molhado[y][x]&&G.idade[y][x]<20)G.idade[y][x]++;
  G.molhado[y][x]=G.chuva&&G.solo[y][x];}
 G.energia=60; salvar();
 if(G.dia%15==0){G.dinheiro+=100;return "CIRIO DE NAZARE! GANHOU R$100";}
 if(G.chuva)return "TOROO! A CHUVA REGOU A ROCA";
 return inverno?"INVERNO AMAZONICO":"VERAO: REGUE AS PLANTAS";}

static const char *casa(void){
 const char *it[]={"DORMIR E SALVAR","FAZER TACACA: JAMBU MANDIOCA PIMENTA","TOMAR TACACA","TOMAR ACAI"};
 int c=menu("CASA DE PALAFITA",it,4);
 if(c==0)return dormir();
 if(c==1){if(G.colheita[0]&&G.colheita[3]&&G.colheita[4]){G.colheita[0]--;G.colheita[3]--;G.colheita[4]--;G.tacaca++;return "TACACA NA CUIA! VALE R$180";}return "FALTAM INGREDIENTES";}
 if(c==2){if(G.tacaca){G.tacaca--;G.energia=60;return "EGUA, QUE TACACA BOM!";}return "SEM TACACA";}
 if(c==3){if(G.colheita[1]){G.colheita[1]--;G.energia=G.energia>35?60:G.energia+25;return "ACAI COM FARINHA: PAI DEGUA";}return "SEM ACAI";}
 return "";}

static const char *feira(void){
 const char *it[]={"VENDER TUDO","MANDIOCA R$10","ACAI R$40","CUPUACU R$30","JAMBU R$15","PIMENTA R$20"};
 int c=menu("FEIRA DO VER O PESO",it,6);
 if(c==0){int t=G.tacaca*180+G.peixe;for(int i=0;i<5;i++){t+=G.colheita[i]*VENDA[i];G.colheita[i]=0;}
  G.tacaca=G.peixe=0;G.dinheiro+=t;
  if(!G.meta&&G.dinheiro>=1000){G.meta=1;return "R$1000! VOCE E O REI DA FEIRA!";}
  return t?"VENDIDO, MANO!":"NADA PARA VENDER";}
 if(c>0){if(G.dinheiro<CUSTO[c-1])return "DINHEIRO CURTO";G.dinheiro-=CUSTO[c-1];G.semente[c-1]++;return "SEMENTE COMPRADA";}
 return "";}

static const char *pescar(void){
 hud("PESCANDO... ESPERE O !");
 for(int i=40+sorte(120);i;i--){espera();if(hit&KA)return "PUXOU CEDO!";}
 hud("! ! ! APERTE A");
 for(int i=35;i;i--){espera();if(hit&KA){int r=sorte(10);
  if(r==0){G.peixe+=150;return "PIRARUCU! R$150";}
  if(r<4){G.peixe+=45;return "TUCUNARE! R$45";}
  G.peixe+=20;return "TAMUATA! R$20";}}
 return "O PEIXE FUGIU";}

static const char *usar(void){
 int x=G.x+G.dx,y=G.y+G.dy; if(x<0||y<0||x>14||y>8)return "";
 char t=MAPA[y][x]; if(t=='H')return casa(); if(t=='F')return feira();
 int p=G.planta[y][x];
 if(G.ferr==0){ if(p&&G.idade[y][x]>=DIAS[p-1]){G.colheita[p-1]++;
   if(p==2)G.idade[y][x]=3;else G.planta[y][x]=0; return "COLHEU!";} return p?"AINDA NAO ESTA MADURO":"";}
 if(G.ferr==2&&t=='~'){G.agua=8;return "REGADOR CHEIO";}
 if(G.energia<=0)return "SEM FORCA: COMA OU DURMA";
 if(G.ferr==4){if(t!='~')return "PESQUE NO IGARAPE";G.energia-=2;return pescar();}
 if(G.ferr==1&&t==':'&&!G.solo[y][x]){G.solo[y][x]=1;G.molhado[y][x]=G.chuva;G.energia-=2;return "TERRA PRONTA";}
 if(G.ferr==1&&t=='.')return "ARE NA ROCA, PERTO DE CASA";
 if(G.ferr==2&&G.solo[y][x]){if(!G.agua)return "ENCHA NO IGARAPE";G.agua--;G.energia--;G.molhado[y][x]=1;return "REGADO";}
 if(G.ferr==3&&G.solo[y][x]&&!p){if(!G.semente[G.sem])return "COMPRE NA FEIRA";
   G.semente[G.sem]--;G.planta[y][x]=G.sem+1;G.idade[y][x]=0;G.energia--;return "PLANTADO";}
 return "";}

int main(void){
 DISP=0x0403; novo();
 /* terra inicial: a roca e marcada no mapa com ':' */
 tudo("A:USAR B:FERRAMENTA R:SEMENTE");
 int pausa=0;
 for(;;){
  espera();
  if(pausa)pausa--;
  int dx=(keys&RT?1:0)-(keys&LF?1:0),dy=dx?0:(keys&DN?1:0)-(keys&UP?1:0);
  if((dx||dy)&&!pausa){int nx=G.x+dx,ny=G.y+dy;G.dx=dx;G.dy=dy;pausa=9;
   if(nx>=0&&nx<15&&ny>=0&&ny<9&&(MAPA[ny][nx]=='.'||MAPA[ny][nx]==':')){
    int ox=G.x,oy=G.y;G.x=nx;G.y=ny;tile(ox,oy);tile(nx,ny);}}
  if(hit&KB){G.ferr=(G.ferr+1)%5;hud("");}
  if(hit&R){G.sem=(G.sem+1)%5;G.ferr=3;hud("");}
  if(hit&KA)tudo(usar());
  if(hit&START){salvar();hud("JOGO SALVO");}
#ifdef HOST
  break;
#endif
 }
#ifdef HOST
 for(int i=0;i<5;i++){G.solo[2][1+i]=G.solo[3][1+i]=1;G.planta[2][1+i]=i+1;G.idade[2][1+i]=9;G.planta[3][1+i]=i+1;G.molhado[3][1+i]=1;}
 tudo("A:USAR B:FERRAMENTA R:SEMENTE");
 extern int printf(const char*,...); extern int putchar(int);
 printf("P6 240 160 255\n");
 for(int i=0;i<240*160;i++){u16 c=VRAM[i];putchar((c&31)*8);putchar((c>>5&31)*8);putchar((c>>10&31)*8);}
#endif
 return 0;
}
