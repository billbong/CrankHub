-- Crank left and right like a jog wheel. A launches each new ball.
local paddle, old, x, y, vx, vy = 200, nil, 200, 202, 2, -3
local lives, left, score, ready, tick = 3, 24, 0, true, 0
local bricks = {}
local board,chain,flash,fx,fy,bonus=1,0,0,0,0,0
local dropX,dropY,power=0,0,0
local names={"FOUNDRY","CANYON","CROWN","ZIGZAG","ORBIT"}
local function layout(i)
    local col,row=i%8,i//8
    local mode=(board-1)%5
    local d=col<4 and col or 7-col
    local drop=0
    if mode==1 then drop=d*12
    elseif mode==2 then drop=(3-d)*14
    elseif mode==3 then drop=col%2*29
    elseif mode==4 then drop=(d==1 or d==2) and 25 or 0 end
    return 13+col*47,43+row*18+drop
end
local function reset()
    for i=0,23 do bricks[i]=true end
    ready,left,chain,dropY,power=true,24,0,0,0
    x,y=paddle,202
end
reset()
local function update(angle, a, dx)
    local turn = (angle-(old or angle)+180)%360-180
    old = angle
    paddle = paddle + turn*1.35 + dx*5
    if paddle < 40 then paddle = 40 end
    if paddle > 360 then paddle = 360 end
    tick = tick + 1
    if flash>0 then flash=flash-1 end
    local cue = 0
    if ready then
        x, y = paddle, 202
        if not a then return 0, 0, score end
        ready, vx, vy, cue = false, board%2==1 and 2 or -2, -3, 3
    end
    if power>0 then power=power-1 end
    if dropY>0 then
        dropY=dropY+2
        if dropY>=204 and dropY<=214 and dropX>=paddle-38 and dropX<=paddle+38 then
            power,dropY,cue=320,0,4
        elseif dropY>224 then dropY=0 end
    end
    x, y = x+vx, y+vy
    if x < 10 and vx < 0 or x > 390 and vx > 0 then vx, cue = -vx, 1 end
    if y < 28 and vy < 0 then vy, cue = -vy, 1 end
    if vy > 0 and y >= 205 and y < 211 and x >= paddle-38 and x <= paddle+38 then
        chain=0
        vx = (x-paddle)/10
        if vx > -0.65 and vx < 0.65 then vx = 0.8 end
        vy, y, cue = -3-(24-left)//12, 204, 2
    end
    if y > 235 then
        lives, ready, chain, dropY, power = lives-1, true, 0, 0, 0
        if lives == 0 then return 1, 5, score end
        return 0, 5, score
    end
    for i=0,23 do
        if bricks[i] then
            local u, v = layout(i)
            if x >= u-3 and x <= u+45 and y >= v-3 and y <= v+16 then
                bricks[i], left = false, left-1
                if chain<6 then chain=chain+1 end
                bonus=100+25*(chain-1)
                score=score+bonus
                if score>999999 then score=999999 end
                flash,fx,fy=14,u+21,v+7
                if left%6==5 then dropX,dropY=fx,fy end
                if power==0 then
                    if y-vy>=v-3 and y-vy<=v+16 then vx=-vx else vy=-vy end
                end
                if left==0 then
                    board=board+1
                    if lives<3 then lives=lives+1 end
                    reset()
                    return 0,6,score
                end
                cue = 2
                break
            end
        end
    end
    return 0, cue, score
end

local function draw()
    label(10,6,"RICOCHET",1)
    label(83,6,"DECK",1)
    digits(113,6,board%1000,3,1)
    if chain>1 then label(254,6,"CHAIN",1) digits(289,6,chain,1,1) end
    label(161,6,"LIVES",1)
    for i=1,lives do disc(194+i*11,9,3,1) end
    digits(319,2,score,6,2)
    rect(2,20,396,2,1)
    rect(2,20,2,208,1)
    rect(396,20,2,208,1)
    for i=0,23 do
        if bricks[i] then
            local u, v = layout(i)
            rect(u,v,43,14,1)
            if i>=8 then rect(u+2,v+2,39,10,0) end
            if i>=16 then rect(u+6,v+5,31,4,1) end
            if i<8 then
                rect(u+3,v+3,37,1,0)
                rect(u+34,v+7,6,4,0)
            end
        end
    end
    if dropY>0 then
        disc(dropX,dropY,8,0) ring(dropX,dropY,7,1)
        label(dropX-2,dropY-3,"P",1)
    end
    if power>0 then
        rect(8,24,power*384//320,2,1)
        label(12,229,"PIERCE",1)
        ring(x,y,7,1)
    end
    if ready then
        for i=1,6 do
            local u=paddle+(board%2==1 and 2 or -2)*i*3
            if u>391 then u=782-u elseif u<9 then u=18-u end
            rect(u,202-i*9,2,2,1)
        end
        rect(94,117,212,59,0)
        line(95,119,305,119,1)
        line(95,174,305,174,1)
        label(105,148,names[(board-1)%5+1],1)
        label(188,148,"CATCH P  PIERCE",1)
        label(148,130,"A LAUNCH",2)
        label(110,157,"TURN CRANK OR USE LEFT / RIGHT",1)
    else
        if flash>0 then
            local d=15-flash
            for j=-1,1,2 do
                rect(fx+j*d*2,fy-d,3,3,1)
                rect(fx+j*d,fy+d,2,2,1)
            end
            rect(fx-13,fy-6,26,10,0)
            label(fx-12,fy-5,"+",1) digits(fx-6,fy-5,bonus,3,1)
        end
        for i=1,4 do disc(x-vx*i,y-vy*i,3-i//2,1) end
    end
    disc(x,y,5,0)
    disc(x,y,4,1)
    rect(paddle-33,211,66,8,1)
    rect(paddle-28,213,56,3,0)
    label(139,230,"B   BACK TO CRANKHUB",1)
end
return update, draw
