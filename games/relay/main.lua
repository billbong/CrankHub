-- Tune three relay stations. Losing the carrier resets only the current hold.
local names = {"BUOY", "SHIP", "BASE"}
local targets = {90, 225, 0}
local widths = {18, 12, 7}
local station, bearing, hold, score = 1, 0, 0, 0
local dwell = 20
local early, first = false, 1

local unlocked = 0
local tick,drift,signal,perfect=0,false,90,0
local function moving(n)
    local wave=(tick//2)%80
    if wave>40 then wave=80-wave end
    return (targets[n]+wave-20)%360
end
local function update(angle, pressed, dx, dy)
    if milestone then unlocked = milestone() end
    tick=tick+1
    if station==1 and score==0 and dy==1 then drift=true end
    if not drift and dy == -1 and station == 1 and unlocked > 0 and unlocked <= 2 then
        station, hold, early = unlocked + 1, 0, false
        first = station
    end
    bearing = angle
    signal=drift and moving(station) or targets[station]
    local delta = (bearing - signal + 180) % 360 - 180
    if delta < -widths[station] or delta > widths[station] then
        hold, early = 0, false
    elseif hold < dwell then
        hold = hold + 1
    end
    if hold==0 then perfect=0
    elseif delta>=-3 and delta<=3 and perfect<20 then perfect=perfect+1 end
    if pressed then
        if hold < dwell then
            early = hold > 0
            return 0, 4, score
        end
        early = false
        score = score + 100 + (drift and 50+perfect*5 or 0)
        if station == 3 then return 2, 6, score end
        if milestone then unlocked = milestone(station) end
        station, hold, perfect = station + 1, 0, 0
        signal=drift and moving(station) or targets[station]
        return 0, 2, score
    end
    return 0, 0, score
end

local function draw()
    label(12, 12, "RELAY", 3)
    digits(334, 12, score, 3, 3)
    stamp(18, 52, 2)
    for i = 1, 3 do
        local y = 82 + i * 26
        ring(19, y, 6, 1)
        if i < first then
            line(16, y, 22, y, 1)
        elseif i < station or score == 300 then
            disc(19, y, 4, 1)
        end
        label(34, y - 7, names[i], 2)
        if station == i then rect(34, y + 10, 46, 2, 1) end
    end

    ring(200, 120, 82, 1)
    ring(200, 120, 46, 1)
    for a = 0, 330, 30 do
        local x, y = polar(a, 89)
        disc(x, y, 2, 1)
    end
    for i=0,5 do
        local u,v=polar((tick*2+i*60)%360,56)
        rect(u-1,v-1,3,3,1)
    end
    if hold>0 then
        arc(0,hold*8,37,3)
        if hold==20 then ring(200,120,40,1) end
    end
    arc(signal, widths[station], 82, 8)
    local x, y = polar(bearing, 74)
    line(200, 120, x, y, 1)
    disc(x, y, 5, 1)
    disc(200, 120, 5, 1)

    label(308, 42, "AIM", 1)
    digits(339, 39, signal, 3, 2)
    label(308, 189, "NOW", 1)
    digits(339, 186, (bearing + 0.5) // 1 % 360, 3, 2)
    line(308, 61, 382, 61, 1)
    line(308, 178, 382, 178, 1)
    label(308, 76, "SIGNAL", 2)
    for i = 1, 5 do
        local h = 8 * i
        local left = 308 + (i - 1) * 15
        rect(left, 142 - h, 11, h, 1)
        if hold < i * 4 then rect(left + 2, 144 - h, 7, h - 4, 0) end
    end
    label(308, 158, hold == dwell and "A LOCK" or hold > 0 and "HOLD" or "TUNE", 2)
    line(12, 208, 387, 208, 1)
    if station==1 and not drift then label(12,191,"DOWN  DRIFT",1) end
    if drift then
        label(12,191,"DRIFT",1)
        digits(56,191,perfect,2,1)
    end
    if early then
        label(12, 215, hold == dwell and "FULL BARS   TAP A AGAIN" or "TOO SOON   WAIT FOR FULL BARS", 2)
    elseif drift then
        label(12,215,"TRACK THE MOVING ARC    CENTER FOR BONUS",1)
    elseif station == 1 and unlocked > 0 and unlocked <= 2 then
        label(12, 215, "UP TO RESUME AT " .. names[unlocked + 1], 1)
    elseif score < 300 then
        label(12, 215, "CRANK TO ARC   HOLD   A TO LOCK", 1)
    end
end

return update, draw
