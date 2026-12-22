#include "arcade.h"
#include "ink.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void home(Arcade *a, int error) {
    a->page = error ? LAUNCH_ERROR : LIBRARY;
    a->tracking = a->offset = a->click = 0;
    a->turn = 0;
}

Action browse(Arcade *a, Input in) {
    a->click = 0;
    if (!a->still) a->animation = (a->animation + 1) % 60000;
    if (a->page == BOOT) {
        if (++a->boot < 65 && !a->still && !in.a && !in.b && !in.horizontal && !in.vertical) return STAY;
        home(a,0);
    }
    if (a->page == SOURCES) {
        if (in.b) home(a,0);
        else if (in.vertical) a->option^=1;
        else if (in.a) return DOWNLOAD;
        return STAY;
    }
    if (a->page == CONFIRM_REMOVE) {
        // Select and confirm on separate presses. B always cancels.
        if (in.b) a->page=DETAILS;
        else if (in.horizontal) a->option=in.horizontal>0;
        else if (in.a) {
            if (a->option) return REMOVE_CART;
            a->page=DETAILS;
        }
        return STAY;
    }
    if (a->page == DETAILS) {
        if (in.b) a->page=GAMES;
        else if (in.a) { a->option=0; a->page=CONFIRM_REMOVE; }
        return STAY;
    }
    if (a->page == GAMES) {
        if (in.b) { a->option=0; a->page=OPTIONS; }
        else if (a->count && in.vertical) {
            a->cursor=(a->cursor+a->count+in.vertical)%a->count;
            a->click=1;
        } else if (a->count && in.a) {
            a->page=DETAILS;
            return INSPECT;
        }
        return STAY;
    }
    if (a->page == LAUNCH_ERROR || a->page == REMOVE_ERROR) {
        if (in.a || in.b) home(a,0);
        return STAY;
    }
    if (a->page == OPTIONS) {
        if (in.b) home(a,0);
        else if (in.vertical) a->option = (a->option+3+in.vertical)%3;
        else if (a->option==0 && in.a) {
            a->page=GAMES;
            a->cursor=a->selected>=GAME_COUNT ? a->selected-GAME_COUNT : 0;
        } else if (in.a || in.horizontal) {
            if (a->option == 1) a->mute ^= 1;
            if (a->option == 2) a->still ^= 1;
        }
        a->click = in.vertical || in.horizontal || in.a;
        return STAY;
    }
    // Up opens a local page only, even when A is pressed on the same tick.
    if (in.vertical<0) {
        a->page=SOURCES;
        a->option=0;
        return STAY;
    }
    if (in.a) return PLAY;
    if (in.b) { a->page=OPTIONS; a->option=0; return STAY; }
    if (a->offset) a->offset -= (a->offset + (a->offset>0 ? 3 : -3))/4;
    int dir = in.horizontal;
    if (in.docked || dir) a->turn=0;
    else if (a->tracking) {
        float change = in.angle-a->last_angle;
        if (change>180) change-=360;
        if (change<-180) change+=360;
        a->turn+=change;
        if (fabsf(a->turn)>=65) {
            dir=a->turn>0 ? 1 : -1;
            a->turn=0;
        }
    }
    a->last_angle=in.angle;
    a->tracking=!in.docked;
    if (dir) {
        int total=GAME_COUNT+a->count;
        a->selected=(a->selected+total+dir)%total;
        a->offset=a->still ? 0 : dir*262;
        a->click=1;
    }
    return STAY;
}

// Chamfered corners, tuned for the one-bit LCD.
static void plate(int x,int y,int w,int h,int r,int on) {
    box(x,y+r,w,h-2*r,on);
    for (int i=0;i<r;i++) {
        box(x+r-i,y+i,w-2*(r-i),1,on);
        box(x+r-i,y+h-1-i,w-2*(r-i),1,on);
    }
}

static void sparkle(int x,int y,int r) {
    line(x-r,y,x+r,y,1); line(x,y-r,x,y+r,1);
    if (r>3) box(x-1,y-1,3,3,1);
}

// Pip is a little wind-up cabinet. Draw from a 32-pixel grid.
static void pip(int x,int y,int z,int t) {
    int wave=(t/9)%2, blink=t%97>90;
#define PART(a,b,w,h,c) box(x+(a)*z,y+(b)*z,(w)*z,(h)*z,c)
    PART(6,26,6,4,0); PART(18,26,6,4,0);
    PART(4,29-wave,8,2,1); PART(18,28+wave,8,2,1);
    PART(13,1,3,5,1); PART(11,0,7,3,1);
    PART(24,16,5,2,1); PART(28,10+wave*3,2,8-wave*3,1);
    PART(26,9+wave*3,6,3,1);
    PART(0,14+wave,4,6,1);
    plate(x+2*z,y+4*z,24*z,23*z,3*z,1);
    plate(x+4*z,y+7*z,20*z,13*z,2*z,0);
    PART(8,11+blink*3,3,blink?1:5,1); PART(17,11+blink*3,3,blink?1:5,1);
    PART(12,16,4,1,1);
    PART(6,23,7,1,0); PART(18,22,2,2,0); PART(21,22,2,2,0);
    PART(6,26,5,2,1); PART(18,26,5,2,1);
#undef PART
}

static void stars(int x,int y,int w,int h,int seed,int n) {
    for (int i=0;i<n;i++) {
        int u=(i*163+seed)%w, v=(i*i*13+i*7+seed*3)%h;
        sparkle(x+u,y+v,i%13 ? 0 : 2);
    }
}

static void brand(int x,int y,int t) {
    int lift=t<16 ? (16-t)*(16-t)/3 : 0;
    pip(x+22,y+29-lift+(int)(3*sinf(t*.16f)),3,t);
    logo_text(x+133,y+52,"CRANKHUB",4,1);
    for (int j=0;j<3;j++) box(x+132,y+84+j*3,196-j*8,1,1);
    text(x+137,y+100,"P O C K E T   A R C A D E",1,1);
    sparkle(x+101,y+25,4); sparkle(x+17,y+113,3); sparkle(x+323,y+99,5);
    sparkle(x+151,y+28,2); sparkle(x+266,y+123,2);
}

void launcher_art(uint8_t *pixels, int width) {
    canvas(pixels,0);
    if (width==32) pip(0,0,1,0);
    else if (width==350) {
        plate(4,4,342,147,10,1); plate(6,6,338,143,9,0);
        brand(0,0,30);
    } else brand(25,42,0);
}

static void sea(int x,int y,int t) {
    stars(x+4,y+3,204,61,24,80);
    disc(x+154,y+29,23,1);
    for (int j=31;j<54;j+=3) box(x+129,y+j,52,1,0);
    for (int i=0;i<3;i++) {
        int u=x+139+i*10, v=y+24-3*i;
        line(u-3,v-2,u,v,0); line(u,v,u+3,v-2,0);
    }
    int slope=(int)(10*sinf(t*.06f));
    for (int i=0;i<100;i++) {
        int h=(100-i)/7, v=y+23+(100-i)*slope/100;
        for (int j=-h;j<=h;j++) if ((i+j)%2==0) dot(x+i,v+j,1);
    }
    for (int j=0;j<39;j++) {
        int w=6+j/8;
        box(x+100-w,y+29+j,w*2+1,1,1);
        if ((j/7)%2) box(x+102-w,y+29+j,w*2-3,1,0);
    }
    box(x+90,y+27,21,3,1); box(x+95,y+20,11,6,1);
    for (int j=0;j<7;j++) box(x+100-j,y+12+j,j*2+1,1,1);
    box(x+100,y+7,1,6,1);
    for (int i=0;i<212;i++) {
        int u=63+(int)(4*sinf(i*.14f+t*.095f)+2*sinf(i*.32f));
        box(x+i,y+u,1,78-u,1);
        for (int v=u+3;v<78;v++) if ((i*2+v)%5==0) dot(x+i,y+v,0);
    }
    for (int s=-1;s<=1;s+=2) for (int j=0;j<42;j++) {
        int u=x+106+s*(70+(int)(14*sinf(j*.12f+t*.025f)));
        int v=y+71-j+(int)(4*cosf(j*.1f+t*.04f)), r=8-j/6;
        disc(u,v,r,1); disc(u,v,r-2,0);
        if (j%5==1) disc(u-s*r/2,v,1,1);
    }
}

static void space(int x,int y,int t) {
    stars(x+4,y+3,204,70,19,108);
    int cx=x+104, cy=y+38;
    disc(cx,cy,30,1);
    for (int i=-27;i<=28;i++) {
        int w=(int)sqrtf(841-i*i);
        int start=(int)(w*.45f+3*sinf(i*.2f));
        if (start<w) box(cx+start,cy+i,w-start,1,0);
        if (i%6==0) box(cx-w+2,cy+i,w,1,0);
    }
    for (int j=-5;j<=5;j++) for (int i=-66;i<=66;i++) {
        int v=(int)(-i*.26f+11*sinf((i+66)*.0238f));
        dot(cx+i,cy+v+j,abs(j)==4 || abs(j)<=1);
    }
    for (int i=0;i<2;i++) {
        float a=t*.045f+i*3.14159f;
        int u=cx+(int)(86*cosf(a)), v=cy+(int)(29*sinf(a));
        disc(u,v,7,0); ring(u,v,6,1); sparkle(u,v,3);
    }
}

static void preview(int x,int y,const Cover *cover,int t) {
    stars(x+4,y+4,200,68,31,64);
    int top=y+6+(int)(4*sinf(t*.08f));
    for (int i=0;i<512;i++) if (cover->stamp[i/8] & (128>>(i%8)))
        box(x+42+(i%32)*4,top+(i/32)*4,4,4,1);
    box(x+1,y+1,36,13,1);
    text(x+7,y+4,"CART",1,0);
    box(x+171,y+64,40,13,0);
    text(x+173,y+67,"R",1,1);
    number(x+182,y+67,cover->revision,4,1,1);
}

static void cabinet(int x,int id,int t,int active,const Arcade *a) {
    const Cover *cover=id>=GAME_COUNT ? &a->covers[id-GAME_COUNT] : NULL;
    const char *name=cover ? cover->title : id==BLACKTIDE ? "BLACKTIDE" : "MOONSHIFT";
    const char *hint=cover ? cover->hint : id==BLACKTIDE ? "SURVIVE THE TIDE" : "CATCH THE STARS";
    plate(x,33,248,172,11,0);
    plate(x+2,35,244,168,10,1);
    plate(x+5,38,238,162,9,0);
    plate(x+9,42,230,33,5,1);
    logo_text(x+122-9*(int)strlen(name),48,name,3,0);
    for (int i=0;i<3;i++) {
        box(x+15,53+4*i,15-i*2,2,0); box(x+218+i*2,53+4*i,15-i*2,2,0);
    }
    plate(x+12,79,224,90,6,1); plate(x+13,80,222,88,5,0);
    if (cover) preview(x+18,85,cover,t);
    else if (id==BLACKTIDE) sea(x+18,85,t);
    else space(x+18,85,t);
    box(x+8,173,232,25,1);
    box(x+32,188,23,4,0); box(x+42,177,3,13,0); disc(x+43,178,7,0);
    disc(x+41,176,2,1);
    for (int i=0;i<2;i++) {
        disc(x+195+i*20,187-i*3,7,0); ring(x+195+i*20,186-i*3,4,1);
    }
    plate(x+65,177,118,17,3,0);
    if (active) text(x+124-3*(int)strlen(hint),182,hint,1,1);
    for (int i=0;i<2;i++) {
        box(x+26+i*166,203,30,5,0); box(x+27+i*166,205,28,2,1);
    }
}

static void game_id(int x,int y,const Cover *c,int on) {
    char id[sizeof c->id];
    for (size_t i=0;i<sizeof id;i++) {
        char ch=c->id[i];
        id[i]=ch>='a' && ch<='z' ? ch-'a'+'A' : ch;
    }
    text(x,y,id,1,on);
}

static void games(const Arcade *a) {
    centered(12,"MANAGE GAMES",2,1);
    line(18,37,382,37,1);
    if (!a->count) {
        centered(96,"NO INSTALLED GAMES",2,1);
        centered(125,"BUILT IN GAMES STAY IN THE LIBRARY",1,1);
        centered(220,"B  OPTIONS",1,1);
        return;
    }
    enum { ROWS=5 };
    int first=a->cursor/ROWS*ROWS;
    number(27,16,a->cursor+1,2,1,1);
    text(45,16,"/",1,1);
    number(57,16,a->count,2,1,1);
    for (int i=first;i<first+ROWS && i<a->count;i++) {
        const Cover *c=&a->covers[i];
        int y=44+(i-first)*33,on=i!=a->cursor;
        if (!on) plate(18,y,364,30,5,1);
        text(30,y+8,c->title,2,on);
        game_id(152,y+11,c,on);
        text(255,y+11,"R",1,on);
        number(262,y+11,c->revision,4,1,on);
        char size[24];
        snprintf(size,sizeof size,"%u BYTES",a->total[i]);
        text(368-6*(int)strlen(size),y+11,size,1,on);
    }
    centered(220,"UP / DOWN    A  GAME INFO    B  OPTIONS",1,1);
}

static void manage(const Arcade *a) {
    int slot=a->cursor;
    const Cover *c=&a->covers[slot];
    centered(12,a->page==DETAILS ? "GAME INFO" : "REMOVE GAME",2,1);
    line(18,37,382,37,1);
    plate(26,49,110,62,6,1);
    plate(28,51,106,58,5,0);
    for (int i=0;i<512;i++) if (c->stamp[i/8] & (128>>(i%8)))
        box(33+(i%32)*3,56+(i/32)*3,3,3,1);
    text(158,51,c->title,3,1);
    text(158,82,"ID",1,1);
    game_id(181,82,c,1);
    text(158,99,"REVISION",1,1);
    number(215,99,c->revision,4,1,1);
    char size[56];
    snprintf(size,sizeof size,"%u BYTES",a->size[slot]);
    text(264,99,size,1,1);
    if (a->page==DETAILS) {
        line(18,124,382,124,1);
        centered(138,a->save,2,1);
        centered(165,a->record,1,1);
        if (a->copies[slot]>1) {
            snprintf(size,sizeof size,"%u COPIES / %u BYTES TOTAL",a->copies[slot],a->total[slot]);
            centered(185,size,1,1);
        }
        centered(220,"A  REMOVE GAME    B  GAME LIST",1,1);
        return;
    }
    centered(127,"SAVES AND BACKUPS STAY",2,1);
    if (a->copies[slot]>1) {
        snprintf(size,sizeof size,"REMOVE ALL %u COPIES / %u BYTES TOTAL",
                 a->copies[slot],a->total[slot]);
        centered(150,size,1,1);
    } else centered(150,"REMOVE THIS GAME FROM THE LIBRARY",1,1);
    for (int i=0;i<2;i++) {
        int x=29+i*178,selected=a->option==i;
        plate(x,172,164,32,6,1);
        if (!selected) plate(x+2,174,160,28,4,0);
        text(x+(i ? 47 : 59),181,i ? "REMOVE" : "KEEP",2,!selected);
    }
    centered(220,"LEFT / RIGHT    A  CONFIRM    B  CANCEL",1,1);
}

void arcade_draw(const Arcade *a, uint8_t *pixels) {
    canvas(pixels,0);
    int t=a->still ? 32 : (int)a->animation;
    if (a->page==BOOT) {
        brand(25,42,(int)a->boot);
        for (unsigned i=0;i<a->boot/5;i++) box(129+i*11,198,8,3,1);
        return;
    }
    if (a->page==SOURCES) {
        logo_text(119,10,"DOWNLOADS",3,1);
        line(15,41,385,41,1);
        for (int i=0;i<2;i++) {
            int y=68+35*i,selected=a->option==i;
            box(40,y,320,26,selected);
            text(55,y+6,i ? "DOCKER   /   LAN" : "GITHUB   /   HTTPS",2,!selected);
        }
        centered(156,"CHOOSE A CATALOG",1,1);
        line(15,215,385,215,1);
        centered(224,"UP / DOWN    A  CONNECT    B  LIBRARY",1,1);
        return;
    }
    if (a->page==GAMES) { games(a); return; }
    if (a->page==DETAILS || a->page==CONFIRM_REMOVE) {
        manage(a);
        return;
    }
    if (a->page==OPTIONS || a->page==LAUNCH_ERROR || a->page==REMOVE_ERROR) {
        pip(25,63,3,t); logo_text(139,36,"CRANKHUB",4,1);
        if (a->page!=OPTIONS) {
            text(142,110,a->page==REMOVE_ERROR ? "REMOVAL FAILED" : "GAME UNAVAILABLE",2,1);
            if (a->page==REMOVE_ERROR) text(143,135,"CHECK FILE ON DATA DISK",1,1);
            text(143,149,"A / B   RETURN TO LIBRARY",1,1);
            return;
        }
        const char *labels[]={"MANAGE GAMES >",
            a->mute?"SOUND     OFF":"SOUND      ON",a->still?"MOTION    LOW":"MOTION   FULL"};
        for (int i=0;i<3;i++) {
            int v=77+i*36, active=i==a->option;
            if (active) plate(135,v,197,30,5,1);
            text(150,v+8,labels[i],2,!active);
        }
        centered(195,a->usage,1,1);
        if (a->skipped) {
            text(28,208,a->available,1,1);
            text(186,208,"FILE SKIPPED / CHECK PACKAGES",1,1);
        } else centered(208,a->available,1,1);
        centered(224,"UP / DOWN    A  SELECT    B  LIBRARY",1,1);
        return;
    }
    for (int y=36;y<210;y+=4)
        for (int x=(y%8)/2;x<400;x+=4) dot(x,y,1);
    int total=GAME_COUNT+a->count;
    for (int i=-2;i<=2;i++) {
        int x=76+a->offset+i*262;
        if (x>399 || x+248<0) continue;
        cabinet(x,(a->selected+i+total)%total,i ? 0 : t,!i,a);
    }
    pip(8,0,1,t); logo_text(49,8,"CRANKHUB",2,1);
    if (a->skipped) text(161,12,"USB CHECK",1,1);
    else text(151,12,"UP  DOWNLOADS",1,1);
    text(241,12,"LIBRARY",1,1);
    plate(300,5,88,20,4,1);
    number(316,12,a->selected+1,2,1,0);
    text(341,12,"/",1,0);
    number(360,12,total,2,1,0);
    box(0,214,400,26,1);
    text(13,224,"< >  OR CRANK",1,0);
    text(159,220,"A  PLAY",2,0);
    text(318,224,"B  OPTIONS",1,0);
}
