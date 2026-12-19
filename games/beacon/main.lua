-- Turn the receiver to the signal, then tap A to lock it.
local bearing, target, score = 0, 90, 0

local function update(angle, pressed)
    bearing = angle
    if pressed and (bearing - target + 10) % 360 <= 20 then
        target = (target + 137) % 360
        score = (score + 1) % 10000
        return 0, 2, score
    end
    return 0, 0, score
end

local function draw()
    label(12, 12, "BEACON", 2)
    digits(330, 12, score, 4, 2)
    ring(200, 120, 80, 1)
    ring(200, 120, 40, 1)
    arc(target, 10, 80, 5)
    local x, y = polar(bearing, 64)
    line(200, 120, x, y, 1)
    disc(x, y, 5, 1)
    label(12, 214, "A TO LOCK", 1)
end

return update, draw
