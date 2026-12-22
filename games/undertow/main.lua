-- Thread four mine gates. Skim a mine for a 50-point bonus.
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

local depths = {120, 78, 162, 110}
local gaps = {44, 40, 36, 32}
local gate, score, x, y = 1, 0, 360, 120
local skim = false

local function update(angle)
    local _, depth = polar(angle, 72)
    y, x = depth, x - 3
    local mid = depths[gate]
    local gap = gaps[gate]
    if hitcircles(72, y, 8, x, mid, 8)
        or hitboxes(64, y - 8, 16, 16, x - 6, 32, 12, mid - gap - 32)
        or hitboxes(64, y - 8, 16, 16, x - 6, mid + gap, 12, 208 - mid - gap) then
        return 1, 5, score
    end
    if x == 72 then skim = hitcircles(72, y, 8, x, mid, 12) end
    if x == 54 then
        score = score + (skim and 150 or 100)
        return 0, skim and 3 or 2, score
    end
    if x < -8 then
        if gate == #depths then return 2, 6, score end
        gate, x, skim = gate + 1, 360, false
    end
    return 0, 0, score
end

local function draw()
    label(10, 8, "UNDERTOW", 2)
    label(174, 11, "GATE", 1)
    digits(208, 8, gate, 1, 2)
    label(222, 8, "/4", 2)
    digits(354, 8, score, 3, 2)
    rect(0, 30, 400, 2, 1)
    rect(0, 208, 400, 2, 1)
    for i = 1, 22 do
        local bx = (i * 73 + x) % 400
        ring(bx, 39 + i * 43 % 162, 1 + i % 2, 1)
    end
    local mid, gap = depths[gate], gaps[gate]
    rect(x - 6, 32, 12, mid - gap - 32, 1)
    rect(x - 6, mid + gap, 12, 208 - mid - gap, 1)
    for j = 36, 202, 7 do
        if j < mid - gap - 3 or j > mid + gap then
            line(x - 4, j + 2, x + 3, j - 1, 0)
        end
    end
    blit(mine, x - 8, mid - 8)
    blit(sub, 64, y - 8)
    if x <= 54 and skim then label(100, 216, "CLOSE CALL +50", 2)
    else label(32, 218, "CRANK TO DIVE    PASS BETWEEN THE MINE AND THE WALL", 1) end
end

return update, draw
