-- Collect ten beacons while moving obstacles cross the arena.
local px,py,beacon,obstacles,remaining
local function nextBeacon()
    beacon={x=140+random(680),y=180+random(240)}
end
initGame=function()
    px,py,remaining=480,320,60*45
    obstacles={}
    for i=1,6 do obstacles[i]={x=120+i*100,y=185+i*36,v=(i%2==0 and 1 or -1)*(1+i*.2)} end
    nextBeacon()
    hint="Arrows move. Collect ten lights before time runs out. Avoid moving bars."
end
updateGame=function()
    local dx,dy=direction()
    local speed=(dx~=0 and dy~=0) and 2.1 or 3
    px=clamp(px+dx*speed,105,855) py=clamp(py+dy*speed,160,450)
    remaining=remaining-1
    for _,o in ipairs(obstacles) do
        o.x=o.x+o.v
        if o.x<110 or o.x>810 then o.v=-o.v end
        if px>o.x-9 and px<o.x+49 and abs(py-o.y)<17 then finish(false) return end
    end
    if hit(px,py,beacon.x,beacon.y,22) then
        score=score+1 sound("reward")
        if score>=10 then finish(true) return end
        nextBeacon()
    end
    if remaining<=0 then finish(false) end
end
renderGame=function()
    outline(90,145,780,320,C.line)
    for _,o in ipairs(obstacles) do box(C.other,o.x,o.y-7,40,14) end
    puck(beacon.x,beacon.y,12,C.accent)
    puck(px,py,9,C.cream)
    label("LIGHTS "..score.." / 10",110,110,20)
    label("TIME "..math.ceil(remaining/60),730,110,20)
end