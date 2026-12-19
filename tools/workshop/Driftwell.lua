local grid,piece,px,py,lines,serial
local shapes={{{0,0},{1,0},{0,1},{1,1}},{{-1,0},{0,0},{1,0},{2,0}},{{0,-1},{0,0},{0,1},{1,1}},{{-1,0},{0,0},{1,0},{0,1}},{{-1,0},{0,0},{0,1},{1,1}}}
local function valid(x,y,p)
    for _,b in ipairs(p) do local a,c=x+b[1],y+b[2]
        if a<1 or a>10 or c>14 or (c>0 and grid[key(a,c)]) then return false end end
    return true
end
local function spawn()
    serial=serial+1 piece=shapes[(serial-1)%#shapes+1] px,py=5,1
    if not valid(px,py,piece) then finish(false) end
end
local function drop()
    if valid(px,py+1,piece) then py=py+1 return true end
    for _,b in ipairs(piece) do
        if py+b[2]<1 then finish(false) return false end
        grid[key(px+b[1],py+b[2])]=serial%3+1
    end
    local y=14
    while y>=1 do
        local full=true for x=1,10 do if not grid[key(x,y)] then full=false end end
        if full then
            for row=y,2,-1 do for x=1,10 do grid[key(x,row)]=grid[key(x,row-1)] end end
            for x=1,10 do grid[key(x,1)]=nil end
            lines=lines+1 score=score+100 sound("reward")
        else y=y-1 end
    end
    if lines>=6 then finish(true) else spawn() end
    return false
end
initGame=function() grid={} serial,lines=0,0 spawn() hint="Clear six rows. Up rotates; Space drops." end
updateGame=function()
    local d=tap("LEFT") and -1 or tap("RIGHT") and 1 or 0
    if d~=0 and valid(px+d,py,piece) then px=px+d end
    if tap("UP") then local rotated={} for _,b in ipairs(piece) do rotated[#rotated+1]={-b[2],b[1]} end
        if valid(px,py,rotated) then piece=rotated end end
    if tap("SPACE") then for i=1,16 do if not drop() then break end end
    elseif tick%(held("DOWN") and 3 or 28)==0 then drop() end
    Flow.set("lines",lines) Flow.set("pieces",serial) Flow.set("x",px) Flow.set("y",py)
    Flow.set("shape",(serial-1)%#shapes+1)
    for row=1,14 do
        local mask=0 for col=1,10 do if grid[key(col,row)] then mask=mask+2^(col-1) end end
        Flow.set("row"..row,mask)
    end
end
renderGame=function()
    card(337,94,286,370)
    local function tile(x,y,c) if y>0 then card(342+(x-1)*27,99+(y-1)*25,25,23,c) end end
    for y=1,14 do for x=1,10 do local v=grid[key(x,y)] if v then tile(x,y,v==1 and C.accent or v==2 and C.cream or C.other) end end end
    for _,b in ipairs(piece) do tile(px+b[1],py+b[2],C.accent) end
    label("LINES "..lines.." / 6",755,206,24)
end
