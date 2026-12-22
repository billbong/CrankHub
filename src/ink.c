#include "ink.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// 1-bit, MSB first. All coordinates clip to the visible area.
static uint8_t *screen;

void canvas(uint8_t *pixels, int white) {
    screen = pixels;
    memset(screen, white ? 255 : 0, PIXELS_BYTES);
}

void dot(int x, int y, int on) {
    if ((unsigned)x >= WIDTH || (unsigned)y >= HEIGHT) return;
    uint8_t *p = &screen[y*STRIDE + x/8];
    int bit = 128 >> (x & 7);
    if (on) *p |= bit; else *p &= ~bit;
}

// A left-aligned masked row touches at most three destination bytes.
void blit(int x,int y,const InkRow *rows,int height) {
    if (x<=-16 || x>=WIDTH || y<=-height || y>=HEIGHT) return;
    int offset=(x+16)%8, first=(x+16)/8-2;
    for (int j=y<0 ? -y : 0;j<height && y+j<HEIGHT;j++) {
        uint32_t mask=(uint32_t)rows[j].mask<<(8-offset);
        uint32_t white=(uint32_t)rows[j].white<<(8-offset);
        for (int k=0;k<3;k++) {
            if ((unsigned)(first+k)>=WIDTH/8) continue;
            uint8_t *p=screen+(y+j)*STRIDE+(first+k);
            int shift=16-8*k;
            *p=(*p & ~(mask>>shift)) | (white>>shift);
        }
    }
}

void box(int x, int y, int w, int h, int on) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x+w > WIDTH) w = WIDTH-x;
    if (y+h > HEIGHT) h = HEIGHT-y;
    if (w <= 0 || h <= 0) return;
    int first = (x+7)/8, end = (x+w)/8;
    for (int j = y; j < y+h; j++) {
        if (first < end) memset(screen+j*STRIDE+first,on ? 255 : 0,end-first);
        for (int i=x; i<x+w && i<first*8; i++) dot(i,j,on);
        for (int i=end*8; i>=x && i<x+w; i++) dot(i,j,on);
    }
}

void line(int x, int y, int u, int v, int on) {
    int dx = abs(u-x), dy = -abs(v-y), e = dx+dy;
    for (;;) {
        dot(x,y,on);
        if (x==u && y==v) break;
        int e2 = 2*e;
        if (e2 >= dy) { e += dy; x += x<u ? 1 : -1; }
        if (e2 <= dx) { e += dx; y += y<v ? 1 : -1; }
    }
}

void ring(int x, int y, int r, int on) {
    int i=r, j=0, e=1-r;
    while (i>=j) {
        dot(x+i,y+j,on); dot(x+j,y+i,on); dot(x-i,y+j,on); dot(x-j,y+i,on);
        dot(x+i,y-j,on); dot(x+j,y-i,on); dot(x-i,y-j,on); dot(x-j,y-i,on);
        if (e < 0) e += 2*j+3;
        else { e += 2*(j-i)+5; i--; }
        j++;
    }
}

void disc(int x, int y, int r, int on) {
    for (int j=-r; j<=r; j++) {
        int dx = (int)sqrtf((float)(r*r-j*j));
        box(x-dx,y+j,2*dx+1,1,on);
    }
}

// Five columns, low bit at the top.
static const uint8_t glyph[][5] = {
    {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,73,62},
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},{8,20,34,0,0},{0,0,34,20,8},
    {8,8,62,8,8},{8,8,8,8,8},{64,32,8,2,1}
};

void text(int x, int y, const char *s, int scale, int on) {
    for (; *s; s++,x+=6*scale) {
        int c = *s;
        int k = c>='A' && c<='Z' ? c-'A'+10 : c>='0' && c<='9' ? c-'0' :
            c=='<'?36 : c=='>'?37 : c=='+'?38 : c=='-'?39 : c=='/'?40 : -1;
        if (k < 0) continue;
        for (int i=0;i<5;i++) for (int j=0;j<7;j++)
            if (glyph[k][i] & (1<<j)) box(x+i*scale,y+j*scale,scale,scale,on);
    }
}

void centered(int y, const char *s, int scale, int on) {
    text((WIDTH-((int)strlen(s)*6-1)*scale)/2,y,s,scale,on);
}

void number(int x, int y, int value, int width, int scale, int on) {
    char buf[10];
    if (width < 1 || width > 9) return;
    buf[width]=0;
    for (int i=width-1; i>=0; i--) {
        buf[i]=(char)('0'+value%10);
        value/=10;
    }
    text(x,y,buf,scale,on);
}

void logo_text(int x,int y,const char *s,int scale,int white) {
    for (; *s; s++,x+=6*scale) {
        if (*s<'A' || *s>'Z') continue;
        for (int j=0;j<7*scale;j++) for (int col=0;col<5;col++)
            if (glyph[*s-'A'+10][col] & (1<<(j/scale)))
                box(x+col*scale+(7*scale-j)/5,y+j,scale+scale/2,1,white);
    }
}
