local tiles,empty,moves
local function slide(dx,dy)
    local col=(empty-1)%4+dx local row=floor((empty-1)/4)+dy
    if col<0 or col>3 or row<0 or row>3 then return false end
    local n=row*4+col+1
    tiles[empty],tiles[n]=tiles[n],0 empty=n return true
end
initGame=function()
    tiles={} for i=1,15 do tiles[i]=i end tiles[16]=0 empty,moves=16,0
    -- A valid reverse walk from the goal guarantees a solvable puzzle.
    for _,d in ipairs({{-1,0},{0,-1},{-1,0},{0,-1},{1,0},{1,0},{0,1},{-1,0}}) do slide(d[1],d[2]) end
    hint="Arrows move the empty square. Put 1–15 in reading order."
end
updateGame=function()
    local dx=tap("LEFT") and -1 or tap("RIGHT") and 1 or 0
    local dy=tap("UP") and -1 or tap("DOWN") and 1 or 0
    if (dx~=0 or dy~=0) and slide(dx,dy) then moves=moves+1 sound() end
    local solved=true for i=1,15 do if tiles[i]~=i then solved=false end end
    if solved then score=max(1,1000-moves*10) finish(true) end
    Flow.set("moves",moves) Flow.set("empty",empty)
end
renderGame=function()
    for i,v in ipairs(tiles) do
        local x,y=313+(i-1)%4*84,101+floor((i-1)/4)*84
        card(x,y,77,77,v==0 and C.ink or v==i and C.accent or C.panel)
        if v~=0 then label(v,x+38,y+38,30,v==i and C.ink or C.cream) else outline(x,y,77,77,C.line) end
    end
    label("MOVES "..moves,480,465,18)
end
