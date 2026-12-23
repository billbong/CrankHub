#include "ink.h"
#include "tide.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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
        centered(166,"B   BACK TO HUB",1,1);
    } else {
        centered(79,g->scene==WON?"DAWN BREAKS":"LOST AT SEA",3,1);
        text(71,119,"SCORE",1,1); number(71,134,g->score,6,2,1);
        text(247,119,"KILLS",1,1); number(247,134,g->kills,4,2,1);
        text(172,119,"WAVE",1,1); number(172,134,g->wave,2,2,1);
        line(71,160,329,160,1);
        centered(174,g->scene==WON ? "A  NEXT VOYAGE   /   B  HUB" : "A   RETRY      B   HUB",1,1);
    }
}

void tide_draw(const Tide *g, uint8_t *pixels, int docked) {
    canvas(pixels,0);
    for (int i=0;i<83;i++) {
        int x=(i*163+g->tick/6)%400, y=20+(i*i*13+i*37)%220;
        line(x,y,x+1+i%4,y,1);
    }
    int x=(int)g->player.x, y=(int)g->player.y;
    if (g->wave==1 && g->age<90) {
        box(131,36,138,26,0);
        text(142,42,"VOYAGE",2,1);
        number(227,42,g->voyage%1000,3,2,1);
        line(132,60,267,60,1);
        centered(68,"A   FIRE BROADSIDE",1,1);
    }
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
    if (g->salvo>157) ring(x,y,10+2*(175-g->salvo),1);
    if (g->salvo) {
        box(x-11,y+15,22,4,0);
        box(x-10,y+16,20*(175-g->salvo)/175,2,1);
    } else {
        for (int i=-1;i<=1;i++) dot(x+3*i,y+15,1);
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
    box(0,0,400,18,1);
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
