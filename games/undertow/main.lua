-- Cross three trenches. Skimming two live mines recharges the pulse.
local sub = sprite(16, 4,
    "......###......." ..
    "......#........." ..
    ".....####......." ..
    "....#######....." ..
    "#..##########..." ..
    "##.####XXXX###.." ..
    "######X####X###." ..
    "######X#XXX#X###" ..
    "######X#XXX#X###" ..
    "######X####X###." ..
    "##.####XXXX###.." ..
    "#..##########..." ..
    "....#######....." ..
    ".....#####......" ..
    ".....#...#......" ..
    "....#######.....",
    "......###......." ..
    "......#........." ..
    ".....####......." ..
    "....#######....." ..
    "...##########..." ..
    "...####XXXX###.." ..
    "..####X####X###." ..
    "######X#XXX#X###" ..
    "######X#XXX#X###" ..
    "..####X####X###." ..
    "...####XXXX###.." ..
    "...##########..." ..
    "....#######....." ..
    ".....#####......" ..
    ".....#...#......" ..
    "....#######.....")
local mine = sprite(16, 6,
    ".......##......." ..
    ".##....##....##." ..
    ".###..####..###." ..
    "..############.." ..
    "...###XXXX###..." ..
    "...##XXXXXX##..." ..
    "..##XX####XX##.." ..
    "####XX####XX####" ..
    "####XX####XX####" ..
    "..##XX####XX##.." ..
    "...##XXXXXX##..." ..
    "...###XXXX###..." ..
    "..############.." ..
    ".###..####..###." ..
    ".##....##....##." ..
    ".......##.......",
    "....##....##...." ..
    "....##....##...." ..
    "....########...." ..
    "...##########..." ..
    "#####XXXXXX#####" ..
    "####XX####XX####" ..
    "..##X######X##.." ..
    "..##X######X##.." ..
    "..##X######X##.." ..
    "..##X######X##.." ..
    "####XX####XX####" ..
    "#####XXXXXX#####" ..
    "...##########..." ..
    "....########...." ..
    "....##....##...." ..
    "....##....##....")

local depths = {120,78,162,110, 88,155,108,136, 158,82,143,116}
local gaps =   {44,40,36,32, 40,40,38,36, 38,36,34,32}
local names = {"SHELF", "RIFT", "ABYSS"}
local gate, zone, clock, score = 1, 1, 0, 0
local x, y, danger, scroll = 360, 120, 120, 360
local charge, pulse, skim, unlock = 2, 0, false, 0

local deep,lap=false,0
local function enter(nextGate)
    gate, clock, x, danger = nextGate, 0, 360, depths[nextGate]
    zone = 1 + (gate - 1) // 4
    pulse, skim = 0, false
end

local function update(angle, pressed, dx, dy)
    if gate == 1 and clock < 65 then
        unlock = milestone()
        if dy==1 then deep=true end
        if not deep and dy == -1 and unlock > 0 and unlock <= 2 then enter(1 + unlock * 4) end
    end
    local _, depth = polar(angle, 72)
    local speed = (zone==3 or lap>0) and 4 or 3
    local crossing = 288 // speed
    y, clock, x = depth, clock + 1, x - speed
    scroll = scroll - speed
    local mid, gap = depths[gate], gaps[gate]
    if zone > 1 or lap>0 then
        local _, wave = polar(90 + (clock - crossing) * (zone + 1), 10)
        danger = mid + wave - 120
    end
    local cue = 0
    if pressed and charge == 2 and x >= 72 then
        charge, pulse, cue = 0, clock, 4
    end
    if (pulse == 0 and hitcircles(72, y, 8, x, danger, 8))
        or hitboxes(64, y - 8, 16, 16, x - 6, 32, 12, mid - gap - 32)
        or hitboxes(64, y - 8, 16, 16, x - 6, mid + gap, 12, 208 - mid - gap) then
        return 1, 5, score
    end
    if x == 72 then skim = pulse == 0 and hitcircles(72, y, 8, x, danger, 12) end
    if clock == crossing + 6 then
        score = score + (skim and 150 or 100)
        if score>999999 then score=999999 end
        if skim and charge < 2 then charge = charge + 1 end
        return 0, skim and 3 or 2, score
    end
    if x < -8 then
        if gate==#depths then
            if not deep then return 2,6,score end
            lap=lap+1
            for i=1,#depths do depths[i]=240-depths[i] end
            charge=2
            enter(1)
            return 0,6,score
        end
        if gate % 4 == 0 then milestone(zone) end
        enter(gate + 1)
    end
    return 0, cue, score
end

local function draw()
    label(10, 8, names[zone], 2)
    label(103, 11, "GATE", 1)
    digits(134, 8, gate, 2, 2)
    label(161, 8, "/12", 2)
    label(222, 11, "A PULSE", 1)
    for i = 1, 2 do
        rect(259 + i * 13, 8, 11, 14, 1)
        if charge < i then rect(261 + i * 13, 10, 7, 10, 0) end
    end
    if deep then digits(319,8,score,6,2)
    else digits(342, 8, score, 4, 2) end
    rect(0, 30, 400, 2, 1)
    rect(0, 208, 400, 2, 1)
    for i = 1, 22 do
        local bx = (i * 73 + scroll) % 400
        ring(bx, 39 + i * 43 % 162, 1 + i % 2, 1)
    end
    for i = 0, 19 do
        local bx = (i * 21 + scroll // 3) % 420 - 12
        local h = (i * 17 + zone * 4) % 9
        rect(bx, 32, 12, h, 1)
        rect(bx + 6, 199 + h, 10, 9 - h, 1)
    end
    local mid, gap = depths[gate], gaps[gate]
    rect(x - 6, 32, 12, mid - gap - 32, 1)
    rect(x - 6, mid + gap, 12, 208 - mid - gap, 1)
    for j = 36, 202, 7 do
        if j < mid - gap - 3 or j > mid + gap then
            line(x - 4, j + 2, x + 3, j - 1, 0)
        end
    end
    if pulse == 0 then
        blit(mine, x - 8, danger - 8)
    elseif clock - pulse < 15 then
        ring(x, danger, 4 + (clock - pulse) * 2, 1)
    end
    for i=0,6 do
        local d=(clock*2+i*9)%64
        ring(61-d,y-d//4+i%3*3,1+d//24,1)
    end
    if pulse==0 then
        for u=100,x-16,12 do rect(u,danger,3,1,1) end
    end
    blit(sub, 64, y - 8)
    if deep then
        rect(6,36,82,13,0) label(10,39,"DEEP",1) digits(45,39,lap%1000+1,4,1)
    elseif gate==1 and clock<65 then
        rect(6,36,110,13,0) label(10,39,"DOWN  ENDLESS",1)
    end
    if x <= 54 and skim then label(100, 216, "CLOSE CALL +50", 2)
    elseif gate == 1 and clock < 65 and unlock > 0 and unlock <= 2 then
        label(36, 218, "UP TO RESUME AT " .. names[unlock + 1] .. "   /   SCORE STARTS AT ZERO", 1)
    elseif pulse > 0 then label(84, 218, "MINE CLEARED   WATCH THE WALLS", 1)
    elseif charge < 2 then label(66, 218, "SKIM TWO MINES TO RECHARGE YOUR PULSE", 1)
    elseif zone == 1 then label(38, 218, "CRANK TO DIVE   /   A CLEARS ONE MINE   /   SKIM +50", 1)
    elseif zone == 2 then label(62, 218, "MINES DRIFT   /   PASS ABOVE OR BELOW", 1)
    else label(65, 218, "FAST CURRENT   /   A CLEARS ONE MINE", 1) end
end

return update, draw
