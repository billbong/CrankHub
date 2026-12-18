#include "tide.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// 1-bit, MSB first. All coordinates clip to the visible area.
static uint8_t *screen;

static void dot(int x, int y, int on) {
    if ((unsigned)x >= WIDTH || (unsigned)y >= HEIGHT) return;
    uint8_t *p = &screen[y*STRIDE + x/8];
    int bit = 128 >> (x & 7);
    if (on) *p |= bit; else *p &= ~bit;
}

static void box(int x, int y, int w, int h, int on) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) dot(x+i,y+j,on);
}

static void line(int x, int y, int u, int v, int on) {
    int dx = abs(u-x), dy = -abs(v-y), e = dx+dy;
    for (;;) {
        dot(x,y,on);
        if (x==u && y==v) break;
        int e2 = 2*e;
        if (e2 >= dy) { e += dy; x += x<u ? 1 : -1; }
        if (e2 <= dx) { e += dx; y += y<v ? 1 : -1; }
    }
}

static void ring(int x, int y, int r, int on) {
    int i=r, j=0, e=1-r;
    while (i>=j) {
        dot(x+i,y+j,on); dot(x+j,y+i,on); dot(x-i,y+j,on); dot(x-j,y+i,on);
        dot(x+i,y-j,on); dot(x+j,y-i,on); dot(x-i,y-j,on); dot(x-j,y-i,on);
        if (e < 0) e += 2*j+3;
        else { e += 2*(j-i)+5; i--; }
        j++;
    }
}

static void disc(int x, int y, int r, int on) {
    for (int j=-r; j<=r; j++) {
        int dx = (int)sqrtf((float)(r*r-j*j));
        line(x-dx,y+j,x+dx,y+j,on);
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

static void text(int x, int y, const char *s, int scale, int on) {
    for (; *s; s++,x+=6*scale) {
        int c = *s;
        int k = c>='A' && c<='Z' ? c-'A'+10 : c>='0' && c<='9' ? c-'0' :
            c=='<'?36 : c=='>'?37 : c=='+'?38 : c=='-'?39 : c=='/'?40 : -1;
        if (k < 0) continue;
        for (int i=0;i<5;i++) for (int j=0;j<7;j++)
            if (glyph[k][i] & (1<<j)) box(x+i*scale,y+j*scale,scale,scale,on);
    }
}

static void centered(int y, const char *s, int scale, int on) {
    text((WIDTH-((int)strlen(s)*6-1)*scale)/2,y,s,scale,on);
}

static void number(int x, int y, int value, int width, int scale, int on) {
    char buf[10];
    buf[width]=0;
    for (int i=width-1; i>=0; i--) {
        buf[i]=(char)('0'+value%10);
        value/=10;
    }
    text(x,y,buf,scale,on);
}

static void tentacle(int x, int y, int sign, int size) {
    for (int part=0; part<65; part++) {
        float a=part*0.058f;
        int cx=x+sign*(int)(size*(0.6f+0.006f*part)*sinf(a));
        int cy=y-(int)(size*(0.016f*part+0.54f*(1-cosf(a))));
        int r=(int)((65-part)*size/155)+2;
        disc(cx,cy,r,1);
        disc(cx,cy,r-2,0);
        if (part%6==0 && r>5) disc(cx-sign*r/2,cy,2,1);
    }
}

void tide_title(uint8_t *pixels, unsigned time) {
    screen = pixels;
    memset(screen,0,PIXELS_BYTES);
    for (int i=0; i<116; i++) {
        int x=(i*163+17)%400, y=(i*i*31+29)%140;
        dot(x,y,1);
        if (i%17==0) { line(x-2,y,x+2,y,1); line(x,y-2,x,y+2,1); }
    }
    disc(314,66,42,1);
    for (int y=66; y<109; y+=3) line(265,y,360,y,0);
    for (int i=0;i<4;i++) {
        int x=280+i*24, y=54-i*7;
        line(x-5,y-2,x,y+1,0); line(x,y+1,x+6,y-3,0);
    }
    for (int i=0;i<50;i++) {
        int x=217+i*5, y=93+i%3*3;
        line(x,y,x+20,y,0);
    }
    // A rotating lighthouse beam passes behind the wordmark.
    int slope=(int)(11*sinf((float)time*0.045f));
    for (int x=0;x<248;x++) {
        int dy=(248-x)*slope/240;
        int r=1+(248-x)/14;
        for (int j=-r;j<=r;j++) if ((x+j)%2==0) dot(x,84+dy+j,1);
    }
    for (int y=92;y<137;y++) {
        int w=7+(y-92)/7;
        line(251-w,y,251+w,y,1);
        if ((y/9)%2) line(253-w,y,249+w,y,0);
    }
    box(240,88,23,4,1); box(245,80,13,6,1);
    for (int i=0;i<8;i++) line(251-i,71+i,251+i,71+i,1);
    line(251,66,251,73,1);
    for (int x=0;x<400;x++) {
        int crest=138+(int)(6*sinf(x*0.076f+time*0.1f)+2*sinf(x*0.31f));
        line(x,crest,x,163,1);
        for (int y=crest+3;y<161;y++) if (((y+2*x)%5)==0) dot(x,y,0);
    }
    tentacle(53,166,1,39); tentacle(356,168,-1,48); tentacle(122,168,1,24);
    for (int i=0;i<9;i++) {
        int x=12+i*28;
        for (int col=0;col<5;col++) for (int j=0;j<7;j++) {
            if (!(glyph["BLACKTIDE"[i]-'A'+10][col] & (1<<j))) continue;
            box(x+col*5+6-j,20+j*6,7,9,0);
        }
    }
    for (int i=0;i<9;i++) for (int col=0;col<5;col++) for (int j=0;j<7;j++)
        if (glyph["BLACKTIDE"[i]-'A'+10][col] & (1<<j))
            box(13+i*28+col*5+6-j,21+j*6,5,6,1);
    box(13,69,105,14,0);
    text(18,73,"COASTAL SURVIVAL",1,1);
    box(0,164,400,76,0);
    box(14,175,206,32,1);
    text(35,184,"A   SET SAIL",2,0);
    text(252,187,"B   BENCHMARKS",1,1);
    centered(221,"D-PAD MOVE   /   CRANK AIM   /   AUTO FIRE",1,1);
}

static void enemy(const Fish *f, int tick) {
    int x=(int)f->pos.x, y=(int)f->pos.y;
    if (f->type == 4) {
        for (int s=-1; s<=1; s+=2)
            for (int i=0; i<3; i++)
                for (int j=0; j<25; j++) {
                    int d=5+i*6+(int)(4*sinf((j+tick)*0.23f+i));
                    box(x+s*d-1,y+j+4,3-j/13,1,1);
                }
        disc(x,y,17,1); disc(x,y,15,0); ring(x,y,13,1);
        for (int s=-1;s<=1;s+=2) for (int j=0;j<6;j++)
            box(x+s*(j+3)-1,y-j,3,5,1);
        box(x-3,y+7,7,2,1);
    } else if (f->type == 3) {
        for (int i=-8;i<=8;i++) {
            int w=8-abs(i);
            dot(x-w,y+i,1); dot(x+w,y+i,1);
        }
        ring(x,y,4,1);
        if (f->age%85>53) ring(x,y,10,1);
    } else if (f->type == 2) {
        for (int j=0;j<3;j++) {
            int a=x-(int)(j*3*f->vel.x), b=y-(int)(j*3*f->vel.y);
            disc(a,b,3-j,1);
        }
    } else {
        disc(x,y,5,1); box(x-3,y-1,7,2,0); dot(x,y,1);
        int s=((tick/7+x)&1)?1:-1;
        for (int i=-1;i<=1;i+=2) {
            line(x+4*i,y-2,x+7*i,y-3+s,1);
            line(x+4*i,y+2,x+6*i,y+4+s,1);
        }
    }
    if (f->flash) ring(x,y,f->type==4?19:8,1);
}

static void panel(const Tide *g, int docked) {
    box(26,60,348,135,0);
    box(29,63,342,129,1);
    box(32,66,336,123,0);
    if (g->scene==REFIT) {
        static const char *left[]={"","WIDE SHOT","RAPID FIRE","FULL REPAIR"};
        static const char *right[]={"","RAPID FIRE","DOUBLE DMG","RAPID FIRE"};
        centered(79,"PICK A REFIT",3,1);
        centered(111,"TAP LEFT OR RIGHT   /   +1 HULL",1,1);
        box(41,135,154,40,1); box(205,135,154,40,1);
        text(47,148,"<",2,0); text(62,148,left[g->wave],2,0);
        text(212,148,right[g->wave],2,0); text(342,148,">",2,0);
    } else if (docked && g->scene==SAIL) {
        centered(86,"PAUSED",4,1);
        centered(137,"UNDOCK TO AIM",2,1);
        centered(166,"B   RETURN TO TITLE",1,1);
    } else {
        centered(79,g->scene==WON?"DAWN BREAKS":"LOST AT SEA",3,1);
        text(71,119,"SCORE",1,1); number(71,134,g->score,6,2,1);
        text(247,119,"KILLS",1,1); number(247,134,g->kills,4,2,1);
        text(55,155,"AVG FPS",1,1); number(103,155,g->avg_fps,2,1,1);
        text(153,155,"LOW FPS",1,1); number(201,155,g->low_fps,2,1,1);
        text(251,155,"MAX MS",1,1); number(293,155,g->max_ms,4,1,1);
        centered(174,"A   RETRY      B   TITLE",1,1);
    }
}

void tide_draw(const Tide *g, uint8_t *pixels, int docked) {
    screen=pixels;
    memset(screen,0,PIXELS_BYTES);
    for (int i=0;i<83;i++) {
        int x=(i*163+g->tick/6)%400, y=20+(i*i*13+i*37)%220;
        line(x,y,x+1+i%4,y,1);
    }
    int x=(int)g->player.x, y=(int)g->player.y;
    for (int i=0;i<FOAM;i++) if (g->foam[i].life)
        dot((int)g->foam[i].pos.x,(int)g->foam[i].pos.y,1);
    for (int i=0;i<FISH;i++) if (g->fish[i].type) enemy(&g->fish[i],g->tick);
    for (int i=0;i<ROUNDS;i++) {
        const Round *r=&g->rounds[i];
        if (!r->life) continue;
        int u=(int)r->pos.x,v=(int)r->pos.y;
        if (r->hostile) { ring(u,v,4,1); ring(u,v,3,1); }
        else { line(u,v,u-(int)r->vel.x,v-(int)r->vel.y,1); box(u,v,2,2,1); }
    }
    if (g->pulse) ring(x,y,5*(22-g->pulse),1);
    if (g->grace && (g->grace/4)%2) ring(x,y,12,1);
    disc(x,y,8,0); ring(x,y,7,1);
    Point a=g->aim;
    int nose=x+(int)(a.x*12), bow=y+(int)(a.y*12);
    for (int i=-5;i<=5;i++)
        line(nose,bow,x-(int)(a.x*4+a.y*i),y-(int)(a.y*4-a.x*i),1);
    disc(x,y,2,0);
    for (int i=17;i<53;i+=6) dot(x+(int)(a.x*i),y+(int)(a.y*i),1);
    ring(x+(int)(a.x*48),y+(int)(a.y*48),3,1);
    memset(screen,0xff,STRIDE*18);
    for (int i=0;i<HULL;i++) {
        box(6+9*i,4,7,10,0);
        if (i>=g->health) box(7+9*i,5,5,8,1);
    }
    text(68,6,"PULSE",1,0);
    for (int i=0;i<8;i++) box(102+i*6,5,i<g->charge?5:1,8,0);
    text(163,6,"WAVE",1,0); number(193,6,g->wave,1,1,0);
    if (g->wave==4) {
        text(213,6,"BOSS",1,0);
        box(242,6,g->boss_hp*66/95,7,0);
    } else {
        number(213,6,(WAVE_TICKS-g->age+49)/50,2,1,0); text(227,6,"S",1,0);
        if (g->combo>1) { text(274,6,"X",1,0); number(281,6,g->combo,1,1,0); }
    }
    number(324,2,g->score,6,2,0);
    if (g->scene!=SAIL || docked) panel(g,docked);
}
