-- Local cartridge template. A swaps the square between two positions.
local right = false

local function update(angle, pressed, dx, dy)
    if pressed then right = not right end
    return 0, 0, 0  -- playing, silent, zero points
end

local function draw()
    label(158, 52, "STARTER", 2)
    line(100, 120, 300, 120, 1)
    local x = right and 300 or 100
    rect(x - 12, 108, 24, 24, 1)
    label(134, 172, "A TO SWITCH", 2)
end

return update, draw
