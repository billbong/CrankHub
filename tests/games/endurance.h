// Feed ordinary input to the real session. Read Lua state only to steer the pilot.
static double value(Session *s,const char *key) {
    lua_State *L=s->game.lua.state;
    for (int fn=1;fn<=2;fn++) for (int i=1;;i++) {
        const char *name=lua_getupvalue(L,fn,i);
        if (!name) break;
        int found=!strcmp(name,key);
        double n=lua_isboolean(L,-1) ? lua_toboolean(L,-1) : lua_tonumber(L,-1);
        lua_pop(L,1);
        if (found) return n;
    }
    fprintf(stderr,"Missing pilot field %s\n",key);
    abort();
}

static void fly(Session *s,float angle,int a,int dx,int dy) {
    Cue c;
    Input in={.angle=angle,.a=a,.dx=dx,.dy=dy,.ms=s->clock.last+20};
    assert(s->phase==SAIL && session_frame(s,in,pixels,&c));
}

static void endurance(Session *s,const char *id) {
    if (!strcmp(id,"skywire")) {
        for (int i=0;i<12000 && value(s,"gates")<108;i++) {
            fly(s,(value(s,"gap")-33)*180/174,0,0,0);
            if (i==32) save("build/dawn25.pbm");
            if (i==2120) save("build/metro25.pbm");
        }
        assert(value(s,"gates")==108 && value(s,"hull")==3 && s->score>17000);
    } else if (!strcmp(id,"ricochet")) {
        for (int i=0;i<45000 && value(s,"board")<4;i++) {
            double diff=value(s,"x")-value(s,"paddle")+((i/80)%7-3)*6;
            fly(s,0,value(s,"ready"),diff>3 ? 1 : diff< -3 ? -1 : 0,0);
            if (i==37) save("build/brick25.pbm");
            if (value(s,"board")==2 && value(s,"ready")) save("build/canyon25.pbm");
        }
        assert(value(s,"board")==4 && s->score>7200);
    } else if (!strcmp(id,"relay")) {
        for (int i=1;i<=63;i++) {
            int wave=i/2%80;
            int target=i<=21 ? 90 : i<=42 ? 225 : 0;
            fly(s,(target+wave-20+360)%360,i%21==0,0,i==1);
            if (i==35) save("build/drift25.pbm");
        }
        assert(s->phase==WON && s->score==750);
    } else if (!strcmp(id,"sungrid")) {
        int route[][7]={{0,4,8},{1,3,5,7},{0,2,3,7,8},{0,1,3,5,6,8},{0,1,2,4,5,6,7}};
        int a=0;
        fly(s,a,1,0,-1);
        for (int i=0;i<5;i++) {
            int cell=4;
            for (int j=0;j<i+3;j++) {
                int next=route[i][j];
                a=(a+40*(next-cell)+360)%360;
                fly(s,a,0,0,0);
                if (i==2 && j==1) save("build/eclipse25.pbm");
                fly(s,a,1,0,0);
                cell=next;
            }
        }
        assert(s->phase==WON && s->score==750);
    } else if (!strcmp(id,"raydash")) {
        const int aim[][6]={{90},{90,0,90},{45,90,135},{270,225,270,45},
            {45,135,135,45,270},{45,135,90,45,270,270}};
        int count[]={1,3,3,4,5,6};
        fly(s,270,0,0,1);
        for (int i=0;i<6;i++) {
            for (int j=0;j<count[i];j++) {
                float a=(360-aim[i][j])%360;
                fly(s,a,0,0,0);
                if (i==5 && !j) save("build/mirror25.pbm");
                fly(s,a,1,0,0);
            }
            for (int j=0;j<32;j++) fly(s,0,0,0,0);
        }
        assert(s->phase==WON && s->score==3800);
    } else if (!strcmp(id,"undertow")) {
        int aim[]={104,70,110,96,79,103,96,87,106,74,126,71};
        for (int lap=0;lap<3;lap++) for (int i=0;i<12;i++)
            for (int j=0;j<(!lap && i<8 ? 123 : 93);j++) {
                fly(s,lap%2 ? 180-aim[i] : aim[i],0,0,1);
                if (lap==1 && i==4 && j==30) save("build/dive25.pbm");
            }
        assert(s->phase==SAIL && value(s,"lap")==3 && s->score==5400);
    } else if (!strcmp(id,"lantern")) {
        for (int i=0;i<24;i++) fly(s,90,!i,1,0);
        assert(s->game.lua.memory.words[0]==152);
        save("build/lantern25.pbm");
    }
    printf("Replay %s score %d, peak %zu\n",id,s->score,s->game.lua.peak);
}
