-- One tap draws a whole ray. Cross multiple stars to chain their light.
-- Launch position, charge cells, stars and mines.
local charts = {
    {150,120,2, {185,120, 230,120}, {100,120}},
    {100,170,4, {145,170, 200,120, 255,70}, {155,119, 271,145}},
    {60,160,3, {95,125, 160,90, 206,90, 265,125}, {175,145, 245,130, 95,75}},
    {325,65,4, {275,65, 190,100, 120,135, 75,135, 90,100}, {163,65, 220,145, 281,151, 71,68}},
    {60,120,5, {95,85, 165,85, 235,155, 305,155, 280,120, 250,120},
        {123,110, 196,73, 262,78, 167,157, 340,75}},
    {50,174,6, {85,139, 155,139, 228,174, 267,174, 325,139, 320,104, 215,104, 179,104},
        {126,154, 285,136, 236,139, 164,73, 76,98, 332,66}}
}

local star = sprite(11, 12,
    ".....#....." .. ".....#....." .. "....###...." .. "....###...." ..
    "..#######.." .. "####XXX####" .. "..#######.." .. "....###...." ..
    "....###...." .. ".....#....." .. ".....#.....",
    ".....#....." .. ".....#....." .. ".....#....." .. "....###...." ..
    "...#####..." .. "#####X#####" .. "...#####..." .. "....###...." ..
    ".....#....." .. ".....#....." .. ".....#.....")
local mine = sprite(13, 1,
    "......#......" .. ".#..#####..#." .. "..##XXXXX##.." .. "..#X#XXX#X#.." ..
    ".#XXX#X#XXX#." .. ".#XXX###XXX#." .. "##XXXX#XXXX##" .. ".#XXX###XXX#." ..
    ".#XXX#X#XXX#." .. "..#X#XXX#X#.." .. "..##XXXXX##.." .. ".#..#####..#." ..
    "......#......")

local stage, x, y, fuel, stars, mines, left
local taken, trail = {}, {}
local mirror,clock=false,0
local danger,lit={},{}
local function flip()
    for i=1,#charts do
        local c=charts[i]
        c[1]=399-c[1]
        for j=4,5 do
            for k=1,#c[j],2 do c[j][k]=399-c[j][k] end
        end
    end
end
local score, bank, angle, wait, glow, resume, combo = 0, 0, 90, 0, 0, 0, 0
local function enter(n)
    stage = n
    local c = charts[n]
    x,y,fuel,stars,mines = c[1],c[2],c[3],c[4],c[5]
    left,glow,combo = #stars // 2,0,0
    for i=1,#stars,2 do taken[i]=false end
    score = bank
end
enter(1)

local function clamp(a,lo,hi)
    if a < lo then return lo end
    if a > hi then return hi end
    return a
end
local function target()
    local u,v = polar(angle,100)
    return clamp(x+u-200,12,387),clamp(y+v-120,40,193)
end

local function update(crank,pressed,dx,dy)
    angle = crank
    clock=clock+1
    if dy==1 and stage==1 and not mirror and wait==0 and fuel==2 then
        mirror=true
        flip()
        enter(1)
    end
    if wait > 0 then
        wait = wait - 1
        if wait == 0 then
            if left == 0 then
                if stage == #charts then return 2,6,score end
                enter(stage+1)
            else
                enter(stage)
            end
        end
        return 0,0,score
    end
    if not mirror and stage == 1 and fuel == charts[1][3] then
        resume = milestone()
        if dy == -1 and resume > 0 and resume < #charts then
            enter(resume+1)
            return 0,3,score
        end
    end
    if glow > 0 then glow = glow-1 end
    local u,v = target()
    for i=1,#mines,2 do danger[i]=sweepcircle(x,y,u,v,4,mines[i],mines[i+1],7) end
    for i=1,#stars,2 do lit[i]=sweepcircle(x,y,u,v,4,stars[i],stars[i+1],6) end
    if not pressed then return 0,0,score end
    for i=1,#mines,2 do
        if danger[i] then
            wait,glow,combo = 42,0,-1
            score = bank
            return 0,5,score
        end
    end
    combo = 0
    for i=1,#stars,2 do
        if not taken[i] and lit[i] then
            taken[i] = true
            left,combo = left-1,combo+1
        end
    end
    local step = 2*(charts[stage][3]-fuel)
    trail[step+1],trail[step+2] = x,y
    x,y,fuel,glow = u,v,fuel-1,16
    if combo > 0 then score = score + 150*combo - 50 end
    if left == 0 then
        score = score + 50*fuel + (mirror and 100 or 0)
        bank,wait = score,32
        if stage < #charts then milestone(stage) end
        return 0,3,score
    elseif fuel == 0 then
        wait,score = 42,bank
        return 0,5,score
    end
    return 0,combo > 0 and 2 or 1,score
end

local function draw()
    label(10,8,"RAYDASH",2)
    label(123,11,"MAP",1)
    digits(149,8,stage,1,2)
    label(168,11,"/ 6",1)
    for i=1,charts[stage][3] do
        rect(207+14*i,9,10,12,1)
        if i>fuel then rect(209+14*i,11,6,8,0) end
    end
    digits(338,8,score,4,2)
    line(9,29,390,29,1)
    line(9,204,390,204,1)
    for i=0,1 do
        local edge = 9+381*i
        for j=0,9 do rect(edge,36+18*j,2,4,1) end
    end
    blit(star,324,214)
    digits(345,212,left,1,2)
    label(362,216,"LEFT",1)
    for i=1,62 do rect(12+(i*103+clock//(3+i%5))%375,36+i*i*43%162,1,1,1) end
    if mirror then label(302,12,"FLIP",1)
    elseif stage==1 and fuel==2 then label(200,196,"DOWN  MIRROR MODE",1) end

    local a,b = x,y
    for i=2*(charts[stage][3]-fuel),2,-2 do
        local u,v = trail[i-1],trail[i]
        if a==x and b==y and glow>0 then
            line(u,v,a,b,1)
            ring(u,v,18-glow,1)
        else
            for j=1,10 do rect(u+(a-u)*j//10,v+(b-v)*j//10,1,1,1) end
        end
        ring(u,v,3,1)
        a,b = u,v
    end
    if wait==0 then
        local u,v = target()
        for i=1,11 do rect(x+(u-x)*i//12,y+(v-y)*i//12,2,2,1) end
        local hit=false
        for i=1,#mines,2 do
            if danger[i] then
                hit=true
                ring(mines[i],mines[i+1],10+(clock//6)%3,1)
            end
        end
        if hit then
            line(u-5,v-5,u+5,v+5,1) line(u-5,v+5,u+5,v-5,1)
        else
            for i=1,#stars,2 do
                if not taken[i] and lit[i] then
                    ring(stars[i],stars[i+1],9+(clock//5)%3,1)
                end
            end
        end
        ring(u,v,6,1)
        disc(u,v,1,1)
    end
    for i=1,#mines,2 do blit(mine,mines[i]-6,mines[i+1]-6) end
    for i=1,#stars,2 do
        if not taken[i] then blit(star,stars[i]-5,stars[i+1]-5) end
    end
    disc(x,y,5,1)
    disc(x,y,3,0)
    disc(x,y,1,1)

    if wait>0 then
        if left==0 then label(125,214,"MAP COMPLETE",2)
        elseif combo<0 then label(89,214,"MINE   TRY AGAIN",2)
        else label(96,214,"OUT OF CHARGE",2) end
    elseif stage==1 and fuel==2 and resume>0 then
        label(60,216,"UP  RESUME MAP",1)
        digits(149,216,resume+1,1,1)
        label(180,216,"A  START FRESH",1)
    elseif glow>0 and combo>1 then label(125,214,"STAR CHAIN",2)
    else
        label(15,216,"CRANK AIM   A DASH    CROSS STARS   AVOID X",1)
    end
end
return update,draw
