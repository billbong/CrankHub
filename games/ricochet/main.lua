-- Crank left and right like a jog wheel. A launches each new ball.
local paddle, old, x, y, vx, vy = 200, nil, 200, 202, 2, -3
local lives, left, score, ready, tick = 3, 24, 0, true, 0
local bricks = {}
for i=0,23 do bricks[i] = true end
local function update(angle, a, dx)
    local turn = (angle-(old or angle)+180)%360-180
    old = angle
    paddle = paddle + turn*1.35 + dx*5
    if paddle < 40 then paddle = 40 end
    if paddle > 360 then paddle = 360 end
    tick = tick + 1
    local cue = 0
    if ready then
        x, y = paddle, 202
        if not a then return 0, 0, score end
        ready, vx, vy, cue = false, 2, -3, 3
    end
    x, y = x+vx, y+vy
    if x < 10 and vx < 0 or x > 390 and vx > 0 then vx, cue = -vx, 1 end
    if y < 28 and vy < 0 then vy, cue = -vy, 1 end
    if vy > 0 and y >= 205 and y < 211 and x >= paddle-38 and x <= paddle+38 then
        vx = (x-paddle)/10
        if vx > -0.65 and vx < 0.65 then vx = 0.8 end
        vy, y, cue = -3-(24-left)//12, 204, 2
    end
    if y > 235 then
        lives, ready = lives-1, true
        if lives == 0 then return 1, 5, score end
        return 0, 5, score
    end
    for i=0,23 do
        if bricks[i] then
            local u, v = 13+(i%8)*47, 43+(i//8)*18
            if x >= u-3 and x <= u+45 and y >= v-3 and y <= v+16 then
                bricks[i], left, score = false, left-1, score+100
                if y-vy >= v-3 and y-vy <= v+16 then vx=-vx else vy=-vy end
                if left==0 then return 2, 6, score end
                cue = 2
                break
            end
        end
    end
    return 0, cue, score
end

local function draw()
    label(10,6,"RICOCHET",1)
    label(161,6,"LIVES",1)
    for i=1,lives do disc(194+i*11,9,3,1) end
    digits(319,2,score,6,2)
    rect(2,20,396,2,1)
    rect(2,20,2,208,1)
    rect(396,20,2,208,1)
    for i=0,23 do
        if bricks[i] then
            local u, v = 13+(i%8)*47, 43+(i//8)*18
            rect(u,v,43,14,1)
            if i>=8 then rect(u+2,v+2,39,10,0) end
            if i>=16 then rect(u+6,v+5,31,4,1) end
        end
    end
    if ready then
        label(148,130,"A LAUNCH",2)
        label(110,157,"TURN CRANK OR USE LEFT / RIGHT",1)
    else
        for i=1,4 do disc(x-vx*i,y-vy*i,3-i//2,1) end
    end
    disc(x,y,5,0)
    disc(x,y,4,1)
    rect(paddle-33,211,66,8,1)
    rect(paddle-28,213,56,3,0)
    label(139,230,"B   BACK TO CRANKHUB",1)
end
return update, draw
