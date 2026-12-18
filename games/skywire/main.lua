-- Thread 18 radio gates. The crank is an altimeter, not a velocity control.
local seed = ...
local tick, y, hull, score, gates, streak = 0, 120, 3, 0, 0, 0
local x, gap, half, speed, trail = 388, 120, 44, 3, 120
local boost, recharge, flash, passed = 0, 0, 0, false
local function choose()
    seed = (seed * 1664525 + 1013904223) & 0x7fffffff
    gap = 72 + (seed >> 10) % 97
    half = 44 - (gates // 3) * 4
    speed = 3 + gates // 6
    x, passed = 388, false
end
choose()

local function update(angle, a, dx, dy)
    tick = tick + 1
    local cue = 0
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
            if d <= 7 then score = score + 50 end
        else
            hull, streak, flash, cue = hull-1, 0, 16, 5
        end
        if hull == 0 then return 1, cue, score end
        if gates == 18 then return 2, 6, score end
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
    for i=0,5 do
        local px = (i*139-tick//3)%460-30
        local py = 39+i*i*39%94
        line(px,py,px+25,py,1)
        line(px+7,py-3,px+18,py-3,1)
    end
    for i=0,9 do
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
    if boost>0 then ring(79,y,20,1) end
    if flash>0 then label(56,y-21,"HIT",1) end
    rect(0,0,400,19,1)
    rect(4,3,392,13,0)
    label(10,6,"SKYWIRE",1)
    label(86,6,"GATE",1)
    digits(118,6,gates,2,1)
    label(132,6,"/18",1)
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
