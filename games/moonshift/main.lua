-- The optional local variant is supplied by the offline packer.
local seed = ...
local rules = variant or {count=24, frames=84, stage=8, ramp=14, hull=3, bonus=10}
local tick, hull, score, chain = 0, rules.hull, 0, 0
local round, age, direction, duration = 0, 0, 0, 0
local shield, cooldown, pulse, burst, result = 0, 0, 0, 0, 0
local ship,perfect,orbit=0,false,1
local focus=false
local function spawn()
    seed = (seed * 1664525 + 1013904223) & 0x7fffffff
    direction = (direction + 55 + (seed >> 8) % 250) % 360
    round, age = round + 1, 0
    orbit=1+(round-1)//rules.count
    duration = rules.frames - ((round-1)%rules.count)//rules.stage * rules.ramp
    if orbit>1 then
        duration=duration-12
        if round%4==0 then duration=duration+10 end
        if orbit%2==0 then direction=(360-direction)%360 end
    end
end
spawn()

local function update(angle, pressed, dx, dy)
    if not variant and round==1 and age<60 and dy==-1 then focus=true end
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
        local width = pulse>0 and 64 or focus and 12 or 24
        if d >= -width and d <= width then
            if chain < 8 then chain = chain + 1 end
            score = score + chain * 10
            perfect=d>=-6 and d<=6
            if perfect then score=score+rules.bonus+(focus and 50 or 0) end
            if score>999999 then score=999999 end
            cue, shield = 2, 1
        else
            hull, chain, cue, shield = hull-1, 0, 5, 0
        end
        burst = 11
        if hull == 0 then result = 1
        elseif variant and round==rules.count then result,cue=2,6
        elseif round%rules.count==0 then
            if hull<rules.hull then hull=hull+1 end
            cooldown,cue=0,6
        end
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
    if not variant then
        label(11,60,"ORBIT",1)
        digits(49,60,orbit%1000,3,1)
        if burst>0 and shield==1 then
            label(315,143,round%24==0 and "ORBIT UP" or perfect and "PERFECT" or "CAUGHT",1)
        end
        local a,b=polar((tick*2)%360,49)
        ring(a,b,3,1)
        if orbit%2==0 then ring(200,120,30,1) end
        if focus then
            label(10,188,"FOCUS +50",1)
            arc(direction,6,109,2)
        elseif round==1 and age<60 then
            label(10,188,"UP  FOCUS",1)
        end
        if chain>=3 then
            for i=1,chain do
                local u,v=polar((tick+45*i)%360,38)
                disc(u,v,2,1)
            end
        end
    end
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
    local width = pulse>0 and 64 or focus and 12 or 24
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
    digits(318,98,(round-1)%rules.count+1,2,2)
    label(342,98,variant and "/12" or "/24",2)
    label(313,175,"A  BOOST",1)
    rect(313,190,72,8,1)
    rect(314,191,70,6,0)
    rect(315,192,68*(225-cooldown)//225,4,1)
    label(10,220,"CRANK TO CATCH",1)
    label(318,220,"B  HUB",1)
end
return update, draw
