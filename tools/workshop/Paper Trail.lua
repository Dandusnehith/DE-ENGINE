local maze,x,y,keys,steps
-- 1 wall, 0 floor, 2 key, 3 exit. Explicit layout is easy to edit in Code Studio.
local rows={
{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
{1,0,0,0,1,0,0,0,0,0,1,0,0,2,1},
{1,0,1,0,1,0,1,1,1,0,1,0,1,0,1},
{1,0,1,0,0,0,1,2,1,0,0,0,1,0,1},
{1,0,1,1,1,0,1,0,1,1,1,0,1,0,1},
{1,0,0,0,1,0,0,0,0,0,1,0,0,0,1},
{1,1,1,0,1,1,1,1,1,0,1,1,1,0,1},
{1,2,0,0,0,0,0,0,1,0,0,0,0,3,1},
{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}}
initGame=function()
    maze={} for r=1,9 do maze[r]={} for c=1,15 do maze[r][c]=rows[r][c] end end
    x,y,keys,steps=2,2,0,0 hint="Find three brass keys. Escape through the green door."
end
updateGame=function()
    local dx=tap("RIGHT") and 1 or tap("LEFT") and -1 or 0
    local dy=tap("DOWN") and 1 or tap("UP") and -1 or 0
    if dx~=0 or dy~=0 then
        if maze[y+dy][x+dx]~=1 then x,y=x+dx,y+dy steps=steps+1 sound() end
        if maze[y][x]==2 then maze[y][x]=0 keys=keys+1 score=score+100 sound("reward") end
        if maze[y][x]==3 and keys==3 then score=score+max(10,500-steps) finish(true) end
    end
    Flow.set("x",x) Flow.set("y",y) Flow.set("keys",keys)
end
renderGame=function()
    for r=1,9 do for c=1,15 do
        local a,b=191+(c-1)*38,105+(r-1)*38
        card(a,b,35,35,maze[r][c]==1 and C.line or C.panel)
        if maze[r][c]==2 then puck(a+18,b+18,7,C.other) end
        if maze[r][c]==3 then card(a+5,b+5,25,25,C.accent) end
    end end
    puck(209+(x-1)*38,123+(y-1)*38,11,C.cream)
    label("KEYS  "..keys.." / 3    STEPS  "..steps,480,465,18)
end
