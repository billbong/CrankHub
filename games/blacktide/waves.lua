-- Trusted built-in prototype. Called only at spawn time, once per group.
-- Returns type, count, delay in 50 Hz ticks and bearing step in degrees.
local wave, time, event = ...
if wave == 4 then
    if event == 0 then return 4, 1, 180, 0 end
    return 1, 2, 135, 32
end
if time == 0 then return 1, 3, 74, 26 end
if wave >= 2 and event % 5 == 2 then return 3, 1, 58, 0 end
if event % 4 == 3 then return 2, wave + 1, 65, 17 end
if wave == 3 and event % 7 == 1 then return 1, 6, 73, 60 end
return 1, wave == 1 and 1 or 2, 57 - 7 * wave - time // 100, 34
