/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Layer812 and contributors
 * R22 optional single-owner framebuffer mirror of VAX serial console.
 * 80x30, 16x24 pixel cells, 1280x720 logical landscape.
 * No second guest, input reader, framebuffer allocation or SD writes.
 */
#include <nuttx/config.h>
#include <nuttx/video/fb.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "bsd_lcd_terminal.h"
#include "bsd_lcd_font8x8.h"

#ifdef SIMHP4_NUTTX_C6
enum { COLS=80, ROWS=28, CW=16, CH=24, BAR=2 };
static bool panel_active;
#else
enum { COLS=80, ROWS=30, CW=16, CH=24, BAR=0 };
#endif

/* Single owner: guest terminal parser, not the host Wi-Fi overlay.
 * 80 columns, 28 guest rows on Tab5. No dynamic allocation. */
typedef struct { unsigned char ch,fg,bg,attr; } vt_cell;
enum { VTBOLD=1, VTUNDER=2, VTREV=4, VTDEC=8, VTCURSOR=16 };
static vt_cell cells[ROWS][COLS];
static unsigned row,col,top,bottom,fg,bg,attr,g0,g1,shift;
static unsigned sr,sc,sfg,sbg,sattr,sg0,sg1,sshift;
static unsigned state,args[16],argc,private_mode,intermediate;
static bool wrap_pending,autowrap,origin,newline_mode,insert_mode;
static bool cursor_visible;
static unsigned char tabs[COLS];
static unsigned dirty;
static unsigned dr,dc;
static unsigned min_u(unsigned a,unsigned b){return a<b?a:b;}
static void damage(unsigned r,unsigned c){
 if(!dirty){dirty=1;dr=r;dc=c;}
 else if(dr!=r||dc!=c)dirty=2;
}
static vt_cell blank(void){return (vt_cell){' ',fg,bg,0};}
static void erase_cells(unsigned r,unsigned a,unsigned b){
 for(unsigned c=a;c<b;c++){cells[r][c]=blank();damage(r,c);}
}
static void scroll_up(unsigned a,unsigned b,unsigned n){
 n=min_u(n,b-a+1);if(!n)return;
 if(n<b-a+1)memmove(cells[a],cells[a+n],(b-a+1-n)*sizeof cells[0]);
 for(unsigned r=b+1-n;r<=b;r++)erase_cells(r,0,COLS);
 dirty=2;
}
static void scroll_down(unsigned a,unsigned b,unsigned n){
 n=min_u(n,b-a+1);if(!n)return;
 if(n<b-a+1)memmove(cells[a+n],cells[a],(b-a+1-n)*sizeof cells[0]);
 for(unsigned r=a;r<a+n;r++)erase_cells(r,0,COLS);
 dirty=2;
}
static void index_down(void){
 if(row==bottom)scroll_up(top,bottom,1);
 else if(row+1<ROWS)row++;
}
static void reverse_index(void){
 if(row==top)scroll_down(top,bottom,1);
 else if(row)row--;
}
static void save_cursor(void){
 sr=row;sc=col;sfg=fg;sbg=bg;sattr=attr;sg0=g0;sg1=g1;sshift=shift;
}
static void restore_cursor(void){
 row=min_u(sr,ROWS-1);col=min_u(sc,COLS-1);fg=sfg;bg=sbg;
 attr=sattr;g0=sg0;g1=sg1;shift=sshift;wrap_pending=false;
}
static void vt_reset(void){
 row=col=top=state=attr=g0=g1=shift=0;bottom=ROWS-1;
 fg=7;bg=0;autowrap=cursor_visible=true;origin=insert_mode=wrap_pending=false;
 /* Preserve BSD console LF behavior until application changes LNM. */
 newline_mode=true;
 for(unsigned c=0;c<COLS;c++)tabs[c]=(c!=0&&c%8==0);
 for(unsigned r=0;r<ROWS;r++)erase_cells(r,0,COLS);
 save_cursor();dirty=2;
}
static unsigned param(unsigned i,unsigned def){
 return i<argc&&args[i]?args[i]:def;
}
static void locate(unsigned r,unsigned c){
 unsigned lo=origin?top:0,hi=origin?bottom:ROWS-1;
 row=lo+min_u(r,hi-lo);col=min_u(c,COLS-1);
}
static void sgr(void){
 for(unsigned i=0;i<argc;i++){
  unsigned a=args[i];
  switch(a){
  case 0:fg=7;bg=0;attr=0;break;
  case 1:attr|=VTBOLD;break;
  case 4:attr|=VTUNDER;break;
  case 7:attr|=VTREV;break;
  case 21:case 22:attr&=~VTBOLD;break;
  case 24:attr&=~VTUNDER;break;
  case 27:attr&=~VTREV;break;
  case 39:fg=7;break;
  case 49:bg=0;break;
  default:
   if(a>=30&&a<=37)fg=a-30;
   else if(a>=40&&a<=47)bg=a-40;
   else if(a>=90&&a<=97)fg=a-90+8;
   else if(a>=100&&a<=107)bg=a-100+8;
   /* Unsupported 256/truecolor forms must not change later attributes. */
   else if((a==38||a==48)&&i+1<argc){
    if(args[i+1]==5)i=min_u(i+2,argc-1);
    else if(args[i+1]==2)i=min_u(i+4,argc-1);
   }
   break;
  }
 }
}
static void csi(unsigned char ch){
 unsigned n=param(0,1),a=args[0];
 unsigned lo=origin?top:0,hi=origin?bottom:ROWS-1;
 if(intermediate)return;
 if(private_mode && ch!='h'&&ch!='l')return;
 switch(ch){
 case 'A':row=row>lo&&n<row-lo?row-n:lo;break;
 case 'B':case 'e':row=min_u(hi,row+n);break;
 case 'C':case 'a':col=min_u(COLS-1,col+n);break;
 case 'D':col=n<col?col-n:0;break;
 case 'E':row=min_u(hi,row+n);col=0;break;
 case 'F':row=row>lo&&n<row-lo?row-n:lo;col=0;break;
 case 'G':case 96:col=min_u(COLS-1,n-1);break;
 case 'd':locate(n-1,col);break;
 case 'H':case 'f':locate(n-1,param(1,1)-1);break;
 case 'J':
  if(a==0){erase_cells(row,col,COLS);for(unsigned r=row+1;r<ROWS;r++)erase_cells(r,0,COLS);}
  if(a==1){for(unsigned r=0;r<row;r++)erase_cells(r,0,COLS);erase_cells(row,0,col+1);}
  if(a==2)for(unsigned r=0;r<ROWS;r++)erase_cells(r,0,COLS);
  break;
 case 'K':
  if(a==0)erase_cells(row,col,COLS);
  if(a==1)erase_cells(row,0,col+1);
  if(a==2)erase_cells(row,0,COLS);
  break;
 case 'X':erase_cells(row,col,min_u(COLS,col+n));break;
 case '@':
  n=min_u(n,COLS-col);
  memmove(&cells[row][col+n],&cells[row][col],(COLS-col-n)*sizeof(vt_cell));
  erase_cells(row,col,col+n);dirty=2;break;
 case 'P':
  n=min_u(n,COLS-col);
  memmove(&cells[row][col],&cells[row][col+n],(COLS-col-n)*sizeof(vt_cell));
  erase_cells(row,COLS-n,COLS);dirty=2;break;
 case 'L':if(row>=top&&row<=bottom)scroll_down(row,bottom,n);break;
 case 'M':if(row>=top&&row<=bottom)scroll_up(row,bottom,n);break;
 case 'S':scroll_up(top,bottom,n);break;
 case 'T':scroll_down(top,bottom,n);break;
 case 'r':{
  unsigned t=param(0,1),b=param(1,ROWS);
  if(t<b&&b<=ROWS){top=t-1;bottom=b-1;locate(0,0);}
  break;
 }
 case 's':save_cursor();break;
 case 'u':restore_cursor();break;
 case 'g':if(a==0)tabs[col]=0;else if(a==3)memset(tabs,0,sizeof tabs);break;
 case 'm':sgr();return; /* SGR must not cancel pending wrap. */
 case 'h':case 'l':
  for(unsigned i=0;i<argc;i++){
   bool on=ch=='h';unsigned mode=args[i];
   if(private_mode=='?'&&mode==6){origin=on;locate(0,0);}
   else if(private_mode=='?'&&mode==7)autowrap=on;
   else if(private_mode=='?'&&mode==25)cursor_visible=on;
   else if(!private_mode&&mode==4)insert_mode=on;
   else if(!private_mode&&mode==20)newline_mode=on;
  }
  break;
 default:return;
 }
 wrap_pending=false;
}
static void vt_feed(unsigned char ch){
 dirty=0;ch&=127;
 if(ch==27){state=(state==5||state==6)?6:1;return;}
 if(ch==24||ch==26){state=0;return;}
 if(state==5){if(ch==7)state=0;return;} /* OSC ignored */
 if(state==6){state=ch=='\\'?0:5;return;} /* ST */
 if(ch==0||ch==7||ch==127)return;
 if(ch==8){if(col)col--;wrap_pending=false;return;} /* VT100 BS is non-destructive */
 if(ch==13){col=0;wrap_pending=false;return;}
 if(ch==10||ch==11||ch==12){if(newline_mode)col=0;index_down();wrap_pending=false;return;}
 if(ch==9){do{col++;}while(col<COLS-1&&!tabs[col]);col=min_u(col,COLS-1);wrap_pending=false;return;}
 if(ch==14){shift=1;return;}if(ch==15){shift=0;return;}
 if(ch<32)return;
 if(state==1){
  state=0;
  switch(ch){
  case '[':state=2;argc=1;memset(args,0,sizeof args);private_mode=intermediate=0;return;
  case ']':case 'P':case '^':case '_':state=5;return;
  case '(':state=3;return;case ')':state=4;return;
  case '#':state=7;return;
  case '7':save_cursor();return;case '8':restore_cursor();return;
  case 'D':index_down();break;case 'E':col=0;index_down();break;
  case 'M':reverse_index();break;case 'H':tabs[col]=1;break;
  case 'c':vt_reset();return;
  default:return;
  }
  wrap_pending=false;return;
 }
 if(state==2){
  if(ch>='0'&&ch<='9'){if(argc<=16)args[argc-1]=min_u(9999,args[argc-1]*10+ch-'0');return;}
  if(ch==';'){if(argc<16)argc++;else intermediate=1;return;}
  if(ch>=0x3c&&ch<=0x3f){private_mode=ch;return;}
  if(ch>=0x20&&ch<=0x2f){intermediate=ch;return;}
  if(ch>=0x40&&ch<=0x7e){state=0;csi(ch);return;}
  state=0;return;
 }
 if(state==3||state==4){if(state==3)g0=ch=='0';else g1=ch=='0';state=0;return;}
 if(state==7){
  state=0;if(ch=='8'){for(unsigned r=0;r<ROWS;r++)for(unsigned c=0;c<COLS;c++)cells[r][c]=(vt_cell){'E',fg,bg,attr};dirty=2;}return;
 }
 if(wrap_pending){col=0;index_down();wrap_pending=false;}
 if(insert_mode&&col+1<COLS){
  memmove(&cells[row][col+1],&cells[row][col],(COLS-col-1)*sizeof(vt_cell));dirty=2;
 }
 unsigned dec=(shift?g1:g0)&&ch>=0x60&&ch<=0x7e;
 cells[row][col]=(vt_cell){ch,fg,bg,attr|(dec?VTDEC:0)};damage(row,col);
 if(col+1<COLS)col++;else wrap_pending=autowrap;
}

static int fd = -1;
static struct fb_videoinfo_s v;
static struct fb_planeinfo_s p;
static unsigned rotated;

static void draw_attributed_cell(unsigned r,unsigned c,unsigned char ch,
                               uint16_t fg,uint16_t bg,unsigned at)
{
  const unsigned char *glyph = font8x8_basic[ch&127];
  uint16_t *fb = p.fbmem;
  unsigned stride = p.stride / 2;
  for (unsigned dy=0; dy<CH; ++dy) {
    unsigned y=r*CH+dy;
    unsigned bits= (dy>=4 && dy<20) ? glyph[(dy-4)/2] : 0;
    for (unsigned dx=0; dx<CW; ++dx) {
      unsigned x=c*CW+dx;
      unsigned pos=rotated ? x*stride+(719-y) : y*stride+x;
      bool on=(bits & (1u<<(dx/2)))!=0;
      if(at&VTBOLD)on|=dx>=2&&(bits&(1u<<((dx-2)/2)));
      if(at&VTDEC){
        unsigned line=0;
        switch(ch){
        case 'q':line=3;break;case 'x':line=12;break;
        case 'l':line=10;break;case 'k':line=9;break;
        case 'm':line=6;break;case 'j':line=5;break;
        case 't':line=14;break;case 'u':line=13;break;
        case 'v':line=7;break;case 'w':line=11;break;
        case 'n':line=15;break;default:break;
        }
        if(line)on=((dy==11||dy==12)&&(((line&1)&&dx<=8)||((line&2)&&dx>=7)))||
                   ((dx==7||dx==8)&&(((line&4)&&dy<=12)||((line&8)&&dy>=11)));
      }
      if((at&VTUNDER)&&dy==20)on=true;
      if((at&VTCURSOR)&&dy>=22)on=true;
      fb[pos]=on?fg:bg;
    }
  }
}
static void draw_physical_cell(unsigned r,unsigned c,unsigned char ch,
                               uint16_t fg,uint16_t bg)
{
  draw_attributed_cell(r,c,ch,fg,bg,0);
}
static const uint16_t vt_palette[16]={
  0x0841,0xa800,0x0540,0xad40,0x0015,0xa815,0x0555,0xbfd7,
  0x528a,0xf800,0x07e0,0xffe0,0x5adf,0xf81f,0x07ff,0xffff
};
static void draw_cell(unsigned r,unsigned c)
{
#ifdef SIMHP4_NUTTX_C6
  if(panel_active) return;
#endif
  vt_cell v=cells[r][c];
  unsigned f=v.fg,b=v.bg;
  if((v.attr&VTBOLD)&&f<8)f+=8;
  if(v.attr&VTREV){unsigned x=f;f=b;b=x;}
  draw_attributed_cell(r+BAR,c,v.ch,vt_palette[f],vt_palette[b],
                       v.attr|((cursor_visible&&r==row&&c==col)?VTCURSOR:0));
}
static void flush(unsigned r, unsigned c, int full)
{
  if (fd<0) return;
#ifdef SIMHP4_NUTTX_C6
  if(panel_active&&!full) return;
#endif
  /* Upstream updatearea flushes whole physical scanlines; use x=0. */
  struct fb_area_s a={.x=0,.y=0,.w=v.xres,.h=v.yres};
  if (!full) { a.y=rotated?c*CW:(r+BAR)*CH; a.h=rotated?CW:CH; }
  if (ioctl(fd,FBIO_UPDATE,(unsigned long)(uintptr_t)&a)<0) {
    close(fd);fd=-1;
    fprintf(stderr,"R22_LCD_UPDATE_FAILED_USB_CONTINUES\n");
  }
}
static void redraw(void)
{
#ifdef SIMHP4_NUTTX_C6
  if(panel_active) return;
#endif
  for(unsigned r=0;r<ROWS;++r)
    for(unsigned c=0;c<COLS;++c) draw_cell(r,c);
  flush(0,0,1);
}
void bsd_lcd_terminal_init(void)
{
  if(fd>=0) return;
  fd=open("/dev/fb0",O_RDWR);
  if(fd<0) goto unavailable;
  memset(&v,0,sizeof(v));memset(&p,0,sizeof(p));
  if(ioctl(fd,FBIOGET_VIDEOINFO,(unsigned long)(uintptr_t)&v)<0 ||
     ioctl(fd,FBIOGET_PLANEINFO,(unsigned long)(uintptr_t)&p)<0 ||
     v.fmt!=FB_FMT_RGB16_565 || p.bpp!=16 || !p.fbmem ||
     !((v.xres==720 && v.yres==1280)||(v.xres==1280 && v.yres==720)) ||
     p.stride < v.xres*2u || (p.stride&1u) ||
     p.fblen < (size_t)p.stride*v.yres) goto unavailable;
  rotated=v.xres==720;
#ifdef SIMHP4_NUTTX_C6
  panel_active=false;
  for(unsigned r=0;r<BAR;r++)for(unsigned c=0;c<COLS;c++)
    draw_physical_cell(r,c,' ',0xbfd7,0x0841);
#endif
  vt_reset();
  redraw();
  if(fd>=0) printf("R22_LCD_TERMINAL_READY %ux%u logical=1280x720 cells=80x30\n",
                  (unsigned)v.xres,(unsigned)v.yres);
  fflush(stdout);return;
unavailable:
  if(fd>=0) close(fd);
  fd=-1;fprintf(stderr,"R22_LCD_UNAVAILABLE_USB_CONTINUES\n");
}
void bsd_lcd_terminal_putc(unsigned char ch)
{
  if(fd<0)return;
  unsigned oldr=row,oldc=col;bool oldvis=cursor_visible;
  vt_feed(ch);
#ifdef SIMHP4_NUTTX_C6
  if(panel_active)return;
#endif
  if(dirty==2){redraw();return;}
  bool moved=oldr!=row||oldc!=col||oldvis!=cursor_visible;
  if(dirty==1){draw_cell(dr,dc);flush(dr,dc,0);}
  if(moved&&oldvis&&!(dirty==1&&dr==oldr&&dc==oldc)){
    draw_cell(oldr,oldc);flush(oldr,oldc,0);
  }
  if(moved&&cursor_visible&&!(dirty==1&&dr==row&&dc==col)){
    draw_cell(row,col);flush(row,col,0);
  }
}
#ifdef SIMHP4_NUTTX_C6
static void draw_bar(bool connected)
{
  static const char left[]="  MACRO   ", right[]="  Wi-Fi   ";
  for(unsigned r=0;r<BAR;r++)for(unsigned c=0;c<COLS;c++){
    unsigned char ch=' ';uint16_t fg=0xbfd7,bg=0x0841;
    if(c>=60&&c<70){fg=0x07e0;ch=r==0?left[c-60]:' ';}
    if(c>=70){fg=connected?0xffff:0x07e0;bg=connected?0x03e0:0x0000;
              ch=r==0?right[c-70]:' ';}
    draw_physical_cell(r,c,ch,fg,bg);
  }
}
void bsd_lcd_terminal_panel(const char (*lines)[81],unsigned count,bool connected)
{
  if(fd<0)return;
  if(!lines){
    bool was=panel_active;panel_active=false;
    draw_bar(connected);
    if(was)redraw();else flush(0,0,1);
    return;
  }
  panel_active=true;draw_bar(connected);
  for(unsigned r=0;r<ROWS;r++){
    bool end=r>=count;
    for(unsigned c=0;c<COLS;c++){
      unsigned char ch=' ';
      if(!end){ch=(unsigned char)lines[r][c];if(!ch){end=true;ch=' ';}}
      draw_physical_cell(r+BAR,c,ch,0xbfd7,0x0841);
    }
  }
  flush(0,0,1);
}
#endif
void bsd_lcd_terminal_finish(void)
{
  if(fd>=0){close(fd);fd=-1;}
}
