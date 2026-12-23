-- Lockmere. Carry the pearl back through the locks to the well.
saveformat(2)
-- The pilot layout stored the region before the map coordinates.
migrate(1,2,32,479)
migrate(1,3,48,271)
migrate(1,1,1,2)
migrate(1,4,0,63)

local stone=sprite(16,1,
"###############."..
"#............#.."..
"#.##########.#.."..
"#.#..........#.."..
"#............#.."..
"#.........#..#.."..
"#............#.."..
"###############."..
"................"..
"#######.########"..
"......#.#......."..
"####..#.#..#####"..
"......#.#......."..
"..#...#.#......."..
"#######.########"..
"................")
local water=sprite(16,1,
"................"..
"....##....##...."..
"..##..####..##.."..
"................"..
"................"..
".......##......."..
".....##..##....."..
"................"..
"................"..
".##....##....##."..
"...####..####..."..
"................"..
"................"..
"....#..........."..
".............#.."..
"................")
local floor=sprite(16,1,"................".."..#.............")
local hero=sprite(13,1,
".....###....."..
"...#######..."..
"..#########.."..
".##XXXXXXX##."..
".##XX#XX#X##."..
".##XXXXXXX##."..
"..#########.."..
"...#XXXXX#..."..
"..##XX#XX##.."..
".###X###X###."..
"###XXXXXXX###"..
"..#########.."..
"...##...##...")
local maps={tilemap(32,
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCBBBCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCBBBCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCBBBCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCCCCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCBBBBBBBCCCACCCCCCCCCCCCCCAA"..
    "AACCCBBBBBBBCCCACCCCCCCCCCCCCCAA"..
    "AACCCBBBBBBBCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA",stone,water,floor),
tilemap(32,
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCBBBBCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCBBBBCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCBBBBCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCBBBBCCCCACCCBBBBBBBBCCCAA"..
    "AACCCCCBBBBCCCCACCCBBBBBBBBCCCAA"..
    "AACCCCCCCCCCCCCACCCBBBBBBBBCCCAA"..
    "AACCCCCCCCCCCCCACCCBBBBBBBBCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCCCCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AACCCCCCCCCCCCCACCCCCCCCCCCCCCAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"..
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA",stone,water,floor)}
local x,y,area,bits,tick,angle=72,152,1,0,0,0
local hint,flash="",0
local function has(b) return bits & b ~= 0 end
local function gy() return area==1 and 152 or 232 end
local function gate() return area==1 and 2 or 4 end
local function clear(u,v)
    return tileat(maps[area],u,v)==3 and
        (has(gate()) or u<240 or u>=256 or v<gy()-8 or v>=gy()+8)
end
local function walk(u,v)
    return clear(u-5,v-5) and clear(u+5,v-5) and clear(u-5,v+5) and clear(u+5,v+5)
end
local function near(u,v) return hitcircles(x,y,6,u,v,12) end
local function score()
    local s=0
    for i=0,5 do if has(1<<i) then s=s+100 end end
    return s
end
local function update(a,press,dx,dy)
    if tick==0 and memory(3)>=1 and memory(3)<=2 and memory(4)>=0 and memory(4)<=63 then
        local u,v=memory(1),memory(2)
        area,bits=memory(3),memory(4)
        if u>=32 and u<480 and v>=48 and v<272 and walk(u,v) and
            (area==1 or has(2)) and (not has(8) or has(4)) then
            x,y=u,v
        else area,bits=1,0 end
    end
    tick,angle=tick+1,a
    if walk(x+dx*2,y) then x=x+dx*2 end
    if walk(x,y+dy*2) then y=y+dy*2 end
    local cue=0
    if flash>0 then flash=flash-1 end
    if area==1 and not has(1) and near(152,72) then bits=bits|1 cue=2 end
    if area==2 and not has(8) and near(408,232) then bits=bits|8 cue=2 milestone(2) end
    if press then
        if not has(gate()) and near(224,gy()) then
            local target=area==1 and 90 or 180
            local d=(angle-target+180)%360-180
            if area==1 and not has(1) then hint,flash,cue="FIND THE BRASS KEY",45,5
            elseif d>=-12 and d<=12 then
                bits=bits|gate() cue=3 flash=0
            else hint,flash,cue="MATCH THE DIAL THEN TAP A",35,5 end
        elseif area==1 and near(456,152) then
            area,x,y,cue,flash=2,56,152,3,0 milestone(1)
        elseif area==2 and near(56,152) then
            area,x,y,cue,flash=1,456,152,3,0
        elseif area==1 and near(72,152) and has(8) then
            for i=1,4 do memory(i,0) end
            milestone(3)
            return 2,6,score()+400
        elseif area==1 and near(392,72) and not has(16) then
            bits=bits|16 hint,flash,cue="SECRET   SUN SEAL",60,4
        elseif area==2 and near(88,248) and not has(32) then
            bits=bits|32 hint,flash,cue="SECRET   MOON SEAL",60,4
        end
    end
    memory(1,x) memory(2,y) memory(3,area) memory(4,bits)
    return 0,cue,score()
end
local function draw()
    local ox,oy=viewport(maps[area],x,y)
    local function mark(u,v,name)
        u,v=u-ox,v-oy
        disc(u,v,12,0) ring(u,v,11,1) ring(u,v,8,1)
        label(u-3,v-3,name,1)
    end
    local task
    if area==1 then
        mark(72,152,"W") mark(456,152,">")
        if not has(1) then mark(152,72,"K") end
        if not has(16) then mark(392,72,"+") end
        task=has(8) and "WEST   A AT WELL" or not has(1) and "KEY K   NORTH EAST" or
             not has(2) and "EAST LOCK   090" or "EAST   A AT >"
    else
        mark(56,152,"<")
        if not has(8) then mark(408,232,"P") end
        if not has(32) then mark(88,248,"+") end
        task=has(8) and "WEST   A AT <" or not has(4) and "SOUTH EAST LOCK   180" or "EAST   PEARL P"
    end
    if not has(gate()) then
        rect(240-ox,gy()-8-oy,16,16,1)
        for i=0,3 do rect(242+i*4-ox,gy()-7-oy,2,14,0) end
        mark(224,gy(),"A")
        if (x-224)^2+(y-gy())^2<=324 then
            task=area==1 and "CRANK 090   A OPEN" or "CRANK 180   A OPEN"
        end
    end
    local u,v=x-ox,y-oy
    disc(u,v,8,0) blit(hero,u-6,v-6)
    if tick%50<25 then line(u-2,v-11,u+2,v-11,1) end
    rect(0,0,400,24,0) line(0,23,399,23,1)
    label(10,5,area==1 and "WELL" or "VAULT",2)
    label(115,9,"SEALS",1)
    for i=0,1 do
        ring(157+i*16,12,5,1)
        if has(16<<i) then disc(157+i*16,12,3,1) end
    end
    digits(207,5,score(),4,2)
    label(290,9,"CRANK",1) digits(337,5,angle,3,2)
    rect(0,213,400,27,0) line(0,213,399,213,1)
    label(10,220,flash>0 and hint or task,2)
end
return update,draw
