local cells,selected,solved,turns
local answer={2,2,2,3,0, 0,0,0,1,0, 0,6,2,4,0, 0,1,0,0,0, 0,1,0,0,0}
-- Tile 1 vertical, 2 horizontal, 3 left/down, 4 left/up, 5 right/up, 6 right/down.
local ports={{0,1,0,1},{1,0,1,0},{1,1,0,0},{1,0,0,1},{0,0,1,1},{0,1,1,0}}
local rotation={2,1,4,5,6,3}
initGame=function()
    cells={} for i,a in ipairs(answer) do cells[i]=a==0 and 0 or rotation[a] end
    selected,turns,solved=1,0,false hint="Connect the left inlet to the bottom outlet. Rotate with Space."
end
local function connected()
    local seen={} local c,entry=1,1
    for _=1,26 do
        if c==22 and ports[cells[c]] and ports[cells[c]][entry]==1 and ports[cells[c]][2]==1 then return true end
        local p=ports[cells[c]]
        if not p or p[entry]~=1 or seen[c] then return false end
        seen[c]=true
        local exit=1 for i=1,4 do if i~=entry and p[i]==1 then exit=i end end
        local col=(c-1)%5
        if (exit==1 and col==0) or (exit==3 and col==4) then return false end
        c=c+({-1,5,1,-5})[exit] entry=({3,4,1,2})[exit]
    end
    return false
end
updateGame=function()
    selected=cursor(selected,5,25)
    if tap("SPACE") and cells[selected]>0 then cells[selected]=rotation[cells[selected]] turns=turns+1 sound()
        if connected() then score=max(100,1000-turns*10) solved=true finish(true) end end
end
renderGame=function()
    for i=1,25 do
        local x=319+(i-1)%5*66 local y=110+floor((i-1)/5)*66
        card(x,y,60,60)
        local p=ports[cells[i]]
        if p then
            puck(x+30,y+30,7,C.accent)
            if p[1]==1 then box(C.accent,x,y+26,30,8) end
            if p[2]==1 then box(C.accent,x+26,y+30,8,30) end
            if p[3]==1 then box(C.accent,x+30,y+26,30,8) end
            if p[4]==1 then box(C.accent,x+26,y,8,30) end
        end
        if selected==i then outline(x-2,y-2,64,64,C.cream) end
    end
    label("IN →",268,139,21,C.other) label("↓ OUT",416,465,17,C.other)
end
