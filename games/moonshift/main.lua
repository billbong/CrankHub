-- The optional local variant is supplied by the offline packer.
local seed = ...
local rules = variant or {count=24, frames=84, stage=8, ramp=14, hull=3, bonus=10}
local tick, hull, score, chain = 0, rules.hull, 0, 0
local round, age, direction, duration = 0, 0, 0, 0
local shield, cooldown, pulse, burst, result = 0, 0, 0, 0, 0
local ship = 0
local function spawn()
    seed = (seed * 1664525 + 1013904223) & 0x7fffffff
    direction = (direction + 55 + (seed >> 8) % 250) % 360
    round, age = round + 1, 0
    duration = rules.frames - (round-1)//rules.stage * rules.ramp
end
spawn()

local function update(angle, pressed)
    ship = angle
    tick = tick + 1
    local cue = 0
    if cooldown > 0 then cooldown = cooldown - 1 end
    if pulse > 0 then pulse = pulse - 1 end
    if pressed and cooldown == 0 then
        cooldown, pulse, cue = 225, 45, 4
    end
    if burst > 0 then
        burst = burst - 1
        if burst == 0 then spawn() end
        return 0, cue, score
    end
    age = age + 1
    if age == duration then
        local d = (angle-direction+180)%360 - 180
        local width = pulse > 0 and 64 or 24
        if d >= -width and d <= width then
            if chain < 8 then chain = chain + 1 end
            score = score + chain * 10
            if d >= -6 and d <= 6 then score = score + rules.bonus end
            cue, shield = 2, 1
        else
            hull, chain, cue, shield = hull-1, 0, 5, 0
        end
        burst = 11
        if hull == 0 then result = 1
        elseif round == rules.count then result, cue = 2, 6 end
    end
    return result, cue, score
end

local function spark(x,y,r)
    line(x-r,y,x+r,y,1)
    line(x,y-r,x,y+r,1)
    rect(x-1,y-1,3,3,1)
end

local function draw()
    for i=1,62 do
        local x,y = (i*163)%400, (i*i*31+tick//5)%240
        if x > 97 and x < 305 then
            if i%13 == 0 then spark(x,y,3) else rect(x,y,1,1,1) end
        end
    end
    ring(200,120,100,1)
    for i=0,345,15 do
        local x,y = polar(i,105)
        rect(x,y,2,2,1)
    end
    disc(200,120,22,1)
    disc(208,115,17,0)
    ring(200,120,23,1)
    spark(206,116,4)
    if burst > 0 then
        local x,y = polar(direction,96)
        ring(x,y,23-burst*2,1)
        if shield == 1 then spark(x,y,burst) else label(174,158,"MISS",2) end
    else
        local radius = 30 + 68*age//duration
        for r=radius+10,96,6 do
            local x,y = polar(direction,r)
            rect(x,y,2,2,1)
        end
        local x,y = polar(direction,radius)
        disc(x,y,8,0)
        spark(x,y,8)
        ring(x,y,4,1)
    end
    local width = pulse>0 and 64 or 24
    arc(ship,width,98,5)
    local x,y = polar(ship,99)
    disc(x,y,8,0)
    ring(x,y,7,1)
    disc(x,y,4,1)
    label(10,12,"MOON",3)
    label(10,36,variant and "RUSH" or "SHIFT",3)
    label(11,84,"HULL",1)
    for i=1,rules.hull do
        ring(i*17,105,6,1)
        if hull>=i then disc(i*17,105,4,1) end
    end
    label(11,147,"CHAIN",1)
    digits(11,160,chain,2,2)
    label(318,12,"SCORE",1)
    digits(318,26,score,6,2)
    label(318,84,"STAR",1)
    digits(318,98,round,2,2)
    label(342,98,variant and "/12" or "/24",2)
    label(313,175,"A  BOOST",1)
    rect(313,190,72,8,1)
    rect(314,191,70,6,0)
    rect(315,192,68*(225-cooldown)//225,4,1)
    label(10,220,"CRANK TO CATCH",1)
    label(318,220,"B  HUB",1)
end
return update, draw
