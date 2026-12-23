-- Work backwards from a fully lit grid. Each pulse is its own inverse.
local boards = {{4}, {0, 8}, {1, 3, 8}, {0, 2, 4, 7}, {1, 2, 3, 6, 8}}
local lamps = {}
local stage, score, cell, charge, bonus = 1, 0, 4, 0, 100
local previous, turn, lastX, lastY = nil, 0, 0, 0
local notice,clock,ripple,origin=0,0,0,4
local eclipse=false
local hard={{0,4,8},{1,3,5,7},{0,2,3,7,8},{0,1,3,5,6,8},{0,1,2,4,5,6,7}}

local function pulse(n)
    lamps[n] = not lamps[n]
    if n % 3 > 0 then lamps[n-1] = not lamps[n-1] end
    if n % 3 < 2 then lamps[n+1] = not lamps[n+1] end
    if n >= 3 then lamps[n-3] = not lamps[n-3] end
    if n < 6 then lamps[n+3] = not lamps[n+3] end
end

local function loadBoard()
    for i = 0, 8 do lamps[i] = true end
    local keys=eclipse and hard[stage] or boards[stage]
    for i=1,#keys do pulse(keys[i]) end
    charge,cell,turn=#keys+(eclipse and 1 or 2),4,0
end
loadBoard()

local function update(angle, pressed, dx, dy)
    clock=clock+1
    if ripple>0 then ripple=ripple-1 end
    if stage==1 and not eclipse and charge==3 and dy==-1 and pressed then
        eclipse,lastY,previous=true,dy,angle
        loadBoard()
        return 0,3,score
    end
    if notice > 0 then notice = notice - 1 end
    if previous then turn = turn + (angle - previous + 180) % 360 - 180 end
    previous = angle
    if dx ~= 0 and dx ~= lastX then
        cell, turn = cell - cell % 3 + (cell + dx) % 3, 0
    elseif dy ~= 0 and dy ~= lastY then
        cell, turn = (cell + 3 * dy) % 9, 0
    else
        while turn >= 40 do cell, turn = (cell + 1) % 9, turn - 40 end
        while turn <= -40 do cell, turn = (cell + 8) % 9, turn + 40 end
    end
    lastX, lastY = dx, dy
    if not pressed then return 0, 0, score end
    notice = 0
    origin,ripple=cell,16
    pulse(cell)
    charge = charge - 1
    for i = 0, 8 do
        if not lamps[i] then
            if charge == 0 then
                loadBoard()
                bonus, notice = 60, 75
                return 0, 4, score
            end
            return 0, 1, score
        end
    end
    score = score + bonus - (2 - charge) * 10 + (eclipse and 60 or 0)
    if stage == #boards then return 2, 6, score end
    stage, bonus = stage + 1, 100
    loadBoard()
    return 0, 2, score
end

local function draw()
    label(14, 14, "SUNGRID", 3)
    digits(333, 14, score, 3, 3)
    line(14, 43, 385, 43, 1)
    stamp(25, 68, 2)
    if eclipse then label(20,186,"ECLIPSE",2)
    elseif stage==1 and charge==3 then
        label(15,182,"UP + A",1)
        label(15,193,"ECLIPSE",1)
    end
    label(27, 119, "GRID", 2)
    digits(28, 145, stage, 1, 3)
    label(54, 152, "/ 5", 2)
    label(299, 68, "PULSES", 2)
    for i = 1, (eclipse and 8 or 7) do
        local x = 299 + (i-1)*12
        rect(x, 94, 9, 23, 1)
        if i > charge then rect(x+1, 95, 7, 21, 0) end
    end
    label(299, 143, "LIGHT", 2)
    label(299, 164, "ALL 9", 2)
    for i = 0, 8 do
        local x, y = 150 + 50 * (i % 3), 75 + 50 * (i // 3)
        local row,col=i//3,i%3
        if row==cell//3 or col==cell%3 then
            local d=(row-cell//3)^2+(col-cell%3)^2
            if d==1 then
                local r=19+(clock//8)%3
                for j=-1,1,2 do rect(x+j*r-1,y-1,3,3,1) end
            end
        end
        if ripple>0 and (row-origin//3)^2+(col-origin%3)^2<=1 then
            ring(x,y,24-ripple,1)
        end
        if cell == i then
            rect(x-23, y-23, 47, 47, 1)
            rect(x-20, y-20, 41, 41, 0)
        end
        if lamps[i] then
            disc(x, y, 11, 1)
            for d = -1, 1, 2 do
                line(x+d*14, y, x+d*17, y, 1)
                line(x, y+d*14, x, y+d*17, 1)
                line(x+d*10, y+10, x+d*12, y+12, 1)
                line(x+d*10, y-10, x+d*12, y-12, 1)
            end
        else
            ring(x, y, 11, 1)
            disc(x, y, 2, 1)
        end
    end
    line(14, 206, 385, 206, 1)
    if notice > 0 then label(81, 218, "OUT OF PULSES   TRY THIS GRID AGAIN", 1)
    else label(48, 218, "CRANK OR DPAD   A FLIPS LAMP AND DIRECT NEIGHBORS", 1) end
end
return update, draw
