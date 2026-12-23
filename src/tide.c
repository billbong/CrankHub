#include "tide.h"
#include <math.h>
#include <string.h>

static unsigned random_below(Tide *g, unsigned n) {
    g->seed = g->seed * 1664525u + 1013904223u;
    return (g->seed >> 8) % n;
}

static Point bearing(float degrees) {
    float a = degrees * 0.017453293f;
    return (Point){sinf(a), -cosf(a)};
}

static Point offset(Point p, Point v, float scale) {
    return (Point){p.x + v.x * scale, p.y + v.y * scale};
}

static float distance2(Point a, Point b) {
    float x = a.x - b.x, y = a.y - b.y;
    return x*x + y*y;
}

static Point towards(Point p, Point target) {
    float d = sqrtf(distance2(p, target));
    if (d < 0.01f) return (Point){0,1};
    return (Point){(target.x-p.x)/d, (target.y-p.y)/d};
}

static void cue(Tide *g, Cue sound) {
    if (sound > g->cue) g->cue = sound;
}

static void spray(Tide *g, Point pos, int count) {
    for (int i = 0; i < count; i++) {
        Point v = {((int)random_below(g,41)-20)*0.1f, ((int)random_below(g,41)-20)*0.1f};
        g->foam[g->next_foam++ % FOAM] = (Fleck){pos, v, 6+(int)random_below(g,9)};
    }
}

static void shot(Tide *g, Point p, Point v, int hostile) {
    for (int i = 0; i < ROUNDS; i++) if (!g->rounds[i].life) {
        float speed = hostile ? 1.65f : 6.4f;
        g->rounds[i] = (Round){offset(p,v,hostile ? 8 : 9),
            {v.x*speed,v.y*speed}, hostile ? 180 : 75, hostile};
        break;
    }
}

static int spawn_group(Tide *g) {
    int rule[4];
    if (!wave_next(&g->script,g->wave,g->age,g->event++,rule)) return 0;
    int type = rule[0];
    g->spawn = rule[2];
    if (g->voyage>1 && type!=4) {
        int pressure=g->voyage<6 ? g->voyage-1 : 5;
        g->spawn-=g->spawn*pressure/22;
        if (type==1 && g->event%4==2) type=2;
    }
    float angle = (float)random_below(g,360);
    for (int n = 0; n < rule[1]; n++, angle += rule[3]) {
        Point dir = bearing(angle);
        Point p;
        if (type == 4) p = (Point){200,-18};
        else {
            // Start beyond the visible edge, away from the pilot.
            float scale = fminf(211/(fabsf(dir.x)+0.001f),121/(fabsf(dir.y)+0.001f));
            p = offset((Point){200,130},dir,scale);
            if (distance2(p,g->player)<6400) p = (Point){400-p.x,260-p.y};
        }
        for (int i = 0; i < FISH; i++) if (!g->fish[i].type) {
            int hp = type == 4 ? 95 : type == 3 ? 5 : type == 2 ? 1 : 2;
            g->fish[i] = (Fish){p,{0,0},type,hp,0,0};
            if (type == 4) g->boss_hp = hp;
            break;
        }
    }
    return 1;
}

static void harm(Tide *g) {
    if (g->grace || g->health <= 0) return;
    g->health--;
    g->grace = 75;
    g->combo = g->chain = 0;
    cue(g, HURT);
    spray(g,g->player,18);
}

static void hit(Tide *g, Fish *f, int power) {
    f->flash = 3;
    f->hp -= power;
    if (f->type == 4) g->boss_hp = f->hp;
    if (f->hp > 0) return;
    g->kills++;
    g->chain = 70;
    if (g->combo < 8) g->combo++;
    g->score += (f->type == 4 ? 500 : f->type == 3 ? 50 : 10) * g->combo;
    if (g->score>999999) g->score=999999;
    spray(g,f->pos,10);
    if (f->type == 4) {
        g->scene = WON;
        cue(g,CHIME);
    }
    f->type = 0;
    if (!g->pulse && ++g->charge == 8) {
        g->charge = 0;
        g->pulse = 22;
        cue(g,BURST);
    }
    cue(g,SINK);
}

static void foe_tick(Tide *g, Fish *f) {
    Point dir = towards(f->pos,g->player);
    int age = f->age++;
    if (f->flash) f->flash--;
    if (f->type == 4) {
        f->pos.x = 200 + 113*sinf(age*0.022f);
        f->pos.y = age < 85 ? age-18 : 67 + 18*sinf((age-85)*0.035f);
        if (age >= 85 && age % (f->hp < 45 ? 54 : 76) == 0) {
            for (int a = 0; a < 360; a += 30) shot(g,f->pos,bearing(a+age*(g->voyage%2 ? 1 : -1)),1);
            shot(g,f->pos,dir,1);
            if (g->voyage>1) {
                shot(g,f->pos,bearing(age*3+12),1);
                shot(g,f->pos,bearing(age*3-12),1);
            }
        }
    } else if (f->type == 3) {
        float d = distance2(f->pos,g->player);
        f->pos = offset(f->pos,dir,d > 10000 ? 0.6f : 0);
        if (age % 85 == 70) shot(g,f->pos,dir,1);
    } else if (f->type == 2) {
        if (age % 74 == 0) f->vel = dir;
        f->pos = offset(f->pos,f->vel,age%74 < 13 ? 0.25f : 1.92f);
    } else {
        f->pos = offset(f->pos,dir,0.62f + 0.055f*g->wave);
    }
    if (distance2(f->pos,g->player) < (f->type == 4 ? 441 : 121)) {
        harm(g);
        if (f->type != 4) f->pos = offset(f->pos,dir,-24);
    }
}

static void bullets(Tide *g) {
    for (int i = 0; i < ROUNDS; i++) {
        Round *r = &g->rounds[i];
        if (!r->life) continue;
        r->life--;
        r->pos = offset(r->pos,r->vel,1);
        if (r->pos.x < -5 || r->pos.x > 405 || r->pos.y < 12 || r->pos.y > 245) {
            r->life = 0;
            continue;
        }
        if (r->hostile) {
            if (distance2(r->pos,g->player) <= 64) {
                harm(g);
                r->life = 0;
            }
            continue;
        }
        for (int j = 0; j < FISH; j++) {
            Fish *f = &g->fish[j];
            if (!f->type) continue;
            int radius = f->type == 4 ? 18 : f->type == 3 ? 10 : 8;
            if (distance2(f->pos,r->pos) <= radius*radius) {
                hit(g,f,g->damage);
                r->life = 0;
                break;
            }
        }
    }
}

int tide_start(Tide *g, unsigned seed) {
    memset(g,0,sizeof *g);
    g->scene = SAIL;
    g->health = HULL;
    g->player = (Point){200,130};
    g->aim = (Point){0,-1};
    g->seed = seed;
    g->voyage = g->wave = g->damage = 1;
    g->grace = 45;
    return wave_start(&g->script);
}

void tide_stop(Tide *g) { lua_end(&g->script); }

void tide_refit(Tide *g, int right) {
    if (g->scene != REFIT) return;
    if (right) {
        if (g->wave == 1) g->rapid = 1;
        if (g->wave == 2) g->damage++;
        if (g->wave == 3) g->rapid++;
    } else {
        if (g->wave == 1) g->spread = 1;
        if (g->wave == 2) g->rapid++;
        if (g->wave == 3) g->health = HULL;
    }
    if (g->health < HULL) g->health++;
    g->wave++;
    g->scene = SAIL;
    g->age = g->spawn = g->event = g->reload = g->pulse = 0;
    g->grace = 55;
    g->player = (Point){200,130};
    memset(g->fish,0,sizeof g->fish);
    memset(g->rounds,0,sizeof g->rounds);
    memset(g->foam,0,sizeof g->foam);
    g->cue = REPAIR;
}

// A separate manual broadside. Kills still build the automatic defensive pulse.
void tide_salvo(Tide *g) {
    if (g->scene!=SAIL || g->salvo) return;
    g->salvo=175;
}

void tide_continue(Tide *g) {
    if (g->scene!=WON) return;
    // Keep the live Lua allocator in place. Each voyage drafts new refits.
    g->voyage++;
    g->wave=0;
    g->scene=REFIT;
    g->salvo=g->rapid=g->spread=g->combo=g->chain=g->charge=g->boss_hp=0;
    g->damage=1;
    g->health=HULL;
    tide_refit(g,0);
}

void tide_tick(Tide *g, int dx, int dy, float angle) {
    if (g->scene != SAIL) return;
    g->cue = SILENT;
    if (g->grace) g->grace--;
    if (g->chain && !--g->chain) g->combo = 0;
    float speed = dx && dy ? 1.42f : 2.0f;
    g->player.x = fminf(390,fmaxf(10,g->player.x+dx*speed));
    g->player.y = fminf(230,fmaxf(29,g->player.y+dy*speed));
    g->aim = bearing(angle);
    if (g->salvo) {
        if (g->salvo>=165 && (175-g->salvo)%5==0) {
            for (int i=-2;i<=2;i++) shot(g,g->player,bearing(angle+i*12),0);
            cue(g,BURST);
        }
        g->salvo--;
    }
    if (g->reload <= 0) {
        shot(g,g->player,g->aim,0);
        if (g->spread) {
            shot(g,g->player,bearing(angle+13),0);
            shot(g,g->player,bearing(angle-13),0);
        }
        g->reload = (g->spread ? 9 : 6) - g->rapid;
        cue(g,FIRE);
    }
    g->reload--;
    if (g->spawn <= 0 && !spawn_group(g)) {
        g->scene = LOST;
        return;
    }
    g->spawn--;
    for (int i = 0; i < FISH; i++) if (g->fish[i].type) foe_tick(g,&g->fish[i]);
    bullets(g);
    if (g->pulse) {
        if (g->pulse == 22) {
            for (int i = 0; i < ROUNDS; i++)
                if (g->rounds[i].hostile) g->rounds[i].life = 0;
            for (int i = 0; i < FISH; i++) {
                Fish *f = &g->fish[i];
                if (f->type && distance2(f->pos,g->player) < 12100) hit(g,f,4);
            }
        }
        g->pulse--;
    }
    for (int i = 0; i < FOAM; i++) {
        Fleck *f = &g->foam[i];
        if (f->life) {
            f->life--;
            f->pos = offset(f->pos,f->vel,1);
        }
    }
    g->tick++;
    g->age++;
    if (g->health <= 0 && g->scene != WON) g->scene = LOST;
    else if (g->wave < 4 && g->age == WAVE_TICKS) {
        g->scene = REFIT;
        cue(g,CHIME);
    }
}
