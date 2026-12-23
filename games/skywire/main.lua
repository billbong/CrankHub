-- Cross successive sectors of 18 radio gates. The crank is an altimeter, not a velocity control.
local seed = ...
local tick, y, hull, score, gates, streak = 0, 120, 3, 0, 0, 0
local x, gap, half, speed, trail = 388, 120, 44, 3, 120
local boost, recharge, flash, passed = 0, 0, 0, false
local sector,toast,perfect=0,0,false
local skies={"DAWN","METRO","ECLIPSE"}
local function choose()
    seed = (seed * 1664525 + 1013904223) & 0x7fffffff
    gap = 72 + (seed >> 10) % 97
    sector=gates//18
    local step=gates%18
    if sector>0 and step%6<3 then
        local shift=step%6*32
        gap=(sector+step//6)%2==0 and 80+shift or 160-shift
    end
    half=44-step//3*4
    speed=3+step//6
    if sector>0 then speed=speed+1 half=half-3 end
    x, passed = 388, false
end
choose()

local function update(angle, a, dx, dy)
    tick = tick + 1
    local cue = 0
    if toast>0 then toast=toast-1 end
    if flash > 0 then flash = flash - 1 end
    if recharge > 0 then recharge = recharge - 1 end
    if boost > 0 then boost = boost - 1 end
    if a and recharge == 0 then
        boost, recharge, cue = 36, 210, 4
    end
    if angle > 180 then angle = 360 - angle end
    trail = y
    y = 33 + (angle * 174 // 180)
    x = x - speed
    if x <= 84 and not passed then
        passed, gates = true, gates + 1
        local d = y-gap
        if d < 0 then d = -d end
        if d <= half-6 or boost > 0 then
            if streak < 6 then streak = streak + 1 end
            score, cue = score + streak*20, 2
            perfect,toast=d<=7,24
            if perfect then score=score+50 end
            if score>999999 then score=999999 end
        else
            hull, streak, flash, cue = hull-1, 0, 16, 5
        end
        if hull == 0 then return 1, cue, score end
        if gates%18==0 then
            if hull<3 then hull=hull+1 end
            recharge,toast,cue=0,48,6
        end
    end
    if x < -22 then choose() end
    return 0, cue, score
end

local function tower(at, start, finish, bar)
    if finish <= start then return end
    rect(at-6,start,13,finish-start,1)
    rect(at-4,start,9,finish-start,0)
    for i=start,finish-9,9 do
        line(at-4,i,at+4,i+8,1)
        line(at+4,i,at-4,i+8,1)
    end
    rect(at-10,bar,21,5,1)
end

local function draw()
    -- A striped sun and two scrolling mountain ridges.
    disc(311,75,31,1)
    for i=0,6 do rect(277,79+i*5,68,2,0) end
    if sector%3==2 then disc(303,69,28,0) end
    if sector%3==1 then
        for i=0,17 do
            local px=i*25-tick%25
            local h=22+((i+tick//25)*37)%42
            rect(px,220-h,21,h,1)
            for k=1,3 do rect(px+3,223-h+5*k,14,2,0) end
        end
    end
    for i=0,5 do
        local px = (i*139-tick//3)%460-30
        local py = 39+i*i*39%94
        line(px,py,px+25,py,1)
        line(px+7,py-3,px+18,py-3,1)
    end
    for i=0,(sector%3==1 and -1 or 9) do
        local px=i*52-(tick//2)%52
        local py=193+(i+tick//104)%3*8
        line(px,225,px+26,py,1)
        line(px+26,py,px+52,225,1)
        line(px+26,py,px+30,py+20,1)
    end
    for i=0,28 do
        local px=i*16-(tick*2)%16
        rect(px,221,11,2,1)
    end
    if sector%3==2 then
        for j=1,21 do
            local u=(j*173-tick//2)%400
            local v=45+j*j*29%125
            rect(u,v,2,2,1)
            if j%5==0 then rect(u-2,v,6,1,1) rect(u,v-2,1,6,1) end
        end
    end
    rect(x-11,20,23,gap-half-20,0)
    rect(x-11,gap+half,23,220-gap-half,0)
    tower(x,20,gap-half,gap-half-4)
    tower(x,gap+half,220,gap+half)
    if not passed then
        for i=110,x-12,9 do rect(i,gap,3,1,1) end
        ring(x,gap,5,1)
    end
    line(32,trail,59,y,1)
    line(42,trail+3,56,y+3,1)
    rect(60,y-8,43,17,0)
    stamp(63,y-8,1)
    if boost>0 then
        ring(79,y,20,1)
        ring(79,y,21+boost%5,1)
    end
    for j=1,5 do
        local t=(tick*3+j*11)%53
        rect(53-t,y+j%3*3-3,3,1,1)
    end
    if flash>0 then label(56,y-21,"HIT",1) end
    rect(0,0,400,19,1)
    rect(4,3,392,13,0)
    label(10,6,"SKYWIRE",1)
    label(70,6,skies[sector%3+1],1)
    digits(118,6,gates%100000,5,1)
    label(254,6,"X",1) digits(263,6,streak,1,1)
    if toast>0 then
        rect(136,29,128,15,0)
        label(144,33,gates%18==0 and "SECTOR CLEAR" or perfect and "BULLSEYE +50" or "GATE CLEAR",1)
    end
    label(184,6,"HULL",1)
    for i=1,hull do rect(208+i*9,6,6,7,1) end
    label(300,6,"PTS",1)
    digits(333,6,score,6,1)
    label(9,229,"CRANK ALTITUDE",1)
    label(146,229,"A SHIELD",1)
    rect(203,229,68,6,1)
    rect(204,230,66,4,0)
    rect(205,231,64*(210-recharge)//210,2,1)
    label(348,229,"B HUB",1)
end
return update, draw
