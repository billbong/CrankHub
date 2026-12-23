-- A midnight delivery through the breakwater.
saveformat(1)
local reef = sprite(16,1,
    "....#######....." .. "..###########..." .. ".###XX######XX.." .. "###XX#######XXX." ..
    "##XX######XXXX#." .. "##X#######XXX##." .. "########XXXX##X." .. ".####XXXXXX##XX." ..
    ".##XXXXXX###XX#." .. ".XXXXXXXX#XXX##." .. "XXXXXXXXXXXX##.." .. ".XXXXXXXXXX##X.." ..
    "..#XXXXXXX##X..." .. "...########X...." .. ".....####......." .. "................")
local wave = sprite(14,17,
    "....#....#...." .. "...#.####.#..." .. ".##........##.",
    "...#....#....." .. "..#.####.#...." .. ".#........###.")
local map = tilemap(48,
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" ..
    "AA.......AAA........BB....AAAA.BB.........BB..AA" ..
    "AA....B..AAAB....B.....B..AAAA....B....B.....BAA" ..
    "AA...B...B......B...B......B...B......B...B...AA" ..
    "AAB.......B..B.......B..B.......B..B.......B..AA" ..
    "AAB........B.B........B.B......AAA.B........B.AA" ..
    "AA..AAAA.......BAAA.......B.B..AAA...B.AA.....AA" ..
    "AA..AAAA.......BAAA.......B..B.AAA...B.AA.....AA" ..
    "AA..AAAAB...B...AAAB...B......BAAAB....AAB...BAA" ..
    "AA..AAAA...B....AAA...B....B...AAA....B.....B.AA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA.....BB....AA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA...........AA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA.....AAAB..AA" ..
    "AA...AAA....B....B.....B....BAAA..B....BAAA..BAA" ..
    "AA...AAA.B......B...B......B.AAA......B.AAA...AA" ..
    "AAB..AAA..B..B....AAAB..B....AAAB..B.......B..AA" ..
    "AAB..AAA...B.B....AAA.B.B....AAA.B.B........B.AA" ..
    "AA..BAAA.......B.BAAA.....B.B........B.B......AA" ..
    "AA..BAAA.......B..B.......B..B.......B..B.....AA" ..
    "AA...AAAB...B......B...B......B...B......B...BAA" ..
    "AA...AAA...AAAAAB.....B....B.....B....B.....B.AA" ..
    "AA.....BB..AAAAA..BB.........BBAAAAAA...BB....AA" ..
    "AA.........AAAAA...............AAAAAA.........AA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" ..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA",reef,wave)
local tower = sprite(15,1,
    ".......#......." .. "......###......" .. ".....#####....." .. "...#########..." ..
    "....#XXXXX#...." .. "....#XXXXX#...." .. "....#XXXXX#...." .. "...#########..." ..
    ".....XX###....." .. ".....X####....." .. "....#####XX...." .. "....####XXX...." ..
    "....##XXX##...." .. "...##XXX####..." .. "..###########..")
local ship = sprite(15,1,
    ".......#......." .. "......##......." .. ".....#X#......." .. "....##X###....." ..
    "...###X####...." .. "..####X#####..." .. ".......#......." .. "###############" ..
    ".#XXXXXXXXXXX#." .. "..###########.." .. "....#######....")
local tx,ty,aim={280,600,168},{88,328,328},{90,225,355}
local sx,sy={392,680,392},{152,200,264}
local x,y,stage,cargo,heading,tick,score=56,88,1,0,90,0,0
local near,aligned,notice=false,false,0
local wind,cool,wake,flare,fx,fy=0,0,0,0,0,0


local function clear(u,v)
    local n=tileat(map,u,v)
    return n==0 or n==2
end
local function afloat(u,v)
    return clear(u-6,v-5) and clear(u+6,v-5) and clear(u-6,v+5) and clear(u+6,v+5)
end
local function aboard(i)
    return (cargo & (1 << (i-1)))~=0
end
local function sail(dx,dy)
    if afloat(x+2*dx,y) then x=x+2*dx end
    if afloat(x,y+2*dy) then y=y+2*dy end
end
local function update(angle,pressed,dx,dy)
    if tick==0 and memory(3)>0 and memory(3)<=3 and memory(4)>=0 and memory(4)<8 then
        local u,v=memory(1),memory(2)
        if u>=32 and u<736 and v>=48 and v<400 and afloat(u,v) then
            x,y,stage,cargo=u,v,memory(3),memory(4)
        end
    end
    tick,heading=tick+1,angle
    if notice>0 then notice=notice-1 end
    local sound=0
    if cool>0 then cool=cool-1 end
    if flare>0 then flare=flare-1 end
    if dx~=0 or dy~=0 then
        wake=20
        if pressed and not near and cool==0 then
            wind,cool,sound,pressed=24,105,4,false
        end
    elseif wake>0 then wake=wake-1 end
    sail(dx,dy)
    if wind>0 then
        sail(dx,dy)
        wind=wind-1
    end
    for i=1,3 do
        if not aboard(i) and hitcircles(x,y,6,sx[i],sy[i],6) then
            cargo=cargo | (1 << (i-1))
            sound=2
            fx,fy,flare=x,y,32
        end
    end
    near=hitcircles(x,y,6,tx[stage],ty[stage],20)
    local error=(heading-aim[stage]+180)%360-180
    aligned=error>=-12 and error<=12
    if pressed then
        if near and aligned then
            fx,fy,flare=tx[stage],ty[stage],32
            milestone(stage)
            stage,near,sound,notice=stage+1,false,3,0
        else
            notice,sound=36,5
        end
    end
    score=300*(stage-1)
    for i=1,3 do if aboard(i) then score=score+100 end end
    if stage==4 then
        for i=1,4 do memory(i,0) end
        return 2,6,score
    end
    memory(1,x)
    memory(2,y)
    memory(3,stage)
    memory(4,cargo)
    return 0,sound,score
end

local function draw()
    local ox,oy=viewport(map,x,y)
    for i=1,3 do
        local u,v=tx[i]-ox,ty[i]-oy
        if i==stage then ring(u,v,20+(tick//10)%3,1) end
        blit(tower,u-7,v-16)
        if i<stage then
            local ax,ay=polar((tick*2+i*120)%360,62)
            line(u,v-11,u+ax-200,v+ay-131,1)
            disc(u,v-11,3,1)
            line(u-10,v-11,u-23,v-16,1)
            line(u+10,v-11,u+23,v-16,1)
        end
        if not aboard(i) then
            local a,b=sx[i]-ox,sy[i]-oy
            ring(a,b,7,1)
            line(a-3,b,a+3,b,1)
            line(a,b-3,a,b+3,1)
        end
    end
    local u,v=x-ox,y-oy
    if flare>0 then
        ring(fx-ox,fy-oy,36-flare,1)
        ring(fx-ox,fy-oy,44-flare,1)
    end
    if wake>0 then ring(u,v,10+(tick%15),1) end
    if wind>0 then ring(u,v,17+(tick%15),1) end
    local a,b=polar(heading,34)
    line(u,v,u+a-200,v+b-120,1)
    disc(u+a-200,v+b-120,2,1)
    blit(ship,u-7,v-5)
    if near then
        local p,q=polar(aim[stage],34)
        ring(u+p-200,v+q-120,7,1)
        if aligned then ring(u+p-200,v+q-120,9,1) end
    end
    rect(0,0,400,32,0)
    line(0,31,399,31,1)
    label(10,8,"LANTERN",2)
    digits(117,8,stage-1,1,2)
    label(134,8,"/3",2)
    digits(188,8,score,4,2)
    -- A chart of the two channels, their east passage and your position.
    rect(256,3,137,25,1)
    rect(257,4,135,23,0)
    rect(257,14,99,3,1)
    for i=1,3 do
        local h,k=258+tx[i]*132//768,4+ty[i]*23//448
        if i==stage then ring(h,k,3,1) elseif i<stage then disc(h,k,2,1) end
        if not aboard(i) then rect(258+sx[i]*132//768,4+sy[i]*23//448,1,1,1) end
    end
    rect(257+x*132//768,3+y*23//448,3,3,1)
    rect(0,211,400,29,0)
    rect(275,219,104,10,1)
    rect(276,220,102,8,0)
    rect(277,221,100*(105-cool)//105,6,1)
    line(0,211,399,211,1)
    if near then
        rect(272,215,124,20,0)
        label(12,219,aligned and "A  LIGHT LAMP" or "CRANK TO RING",2)
        digits(199,219,heading%360,3,2)
        label(246,219,"/",2)
        digits(269,219,aim[stage],3,2)
    elseif notice>0 then label(14,220,"SAIL TO THE BEACON",1)
    else label(14,220,"D PAD SAIL   A + MOVE  GUST   +100 CARGO",1) end
end
return update,draw
